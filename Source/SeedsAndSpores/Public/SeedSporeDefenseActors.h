#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SeedSporeDefenseActors.generated.h"

class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class USeedSporeDataSubsystem;
class FJsonObject;
class ASeedSporeTower;

struct FSeedSporeBugStats
{
    explicit FSeedSporeBugStats(const FJsonObject& UnitData);
    float Health=1, MoveSpeed=200, Armor=0;
    int32 LeakPoints=1;
    FString ArmorType, TargetedAs;
};

UCLASS()
class SEEDSANDSPORES_API ASeedSporeCreep : public AActor
{
    GENERATED_BODY()

public:
    ASeedSporeCreep();

    void InitializeCreep(const FJsonObject& UnitData, const TArray<FVector>& InRoute, float HealthScale=1.f);
    void ReceiveHit(float Damage,ASeedSporeTower* Source=nullptr);
    bool Stunned() const {return Slows.Contains(0.f);}
    bool Poisoned() const {return !Poisons.IsEmpty() || VenomLeft>0;}
    bool Chilled() const {return SpeedFactor<.999f;}
    bool Scorched() const {return FlameLeft>0 || HeatFlash>0;}
    float HeatFlash=0.f, AreaFlash=0.f;
    FLinearColor AreaHue=FLinearColor::White;
    bool Exposed() const {return GetArmor()<Armor;}
    bool CanHold() const {return !Stunned() && Acquisition>=251.f;}
    void Slow(float Factor, float Duration,ASeedSporeTower* Source=nullptr);
    void RecordArea(ASeedSporeTower* Source,FName Kind,float Amount);
    friend class ASeedSporeDefenseHUD;
    float GetHealthFraction() const { return FMath::Clamp(Health / MaxHealth, 0.f, 1.f); }
    bool IsFlying() const { return bFlying; }

    bool IsAlive() const { return bAlive; }
    FVector DisplayPoint() const {return GetActorLocation()+VisualShift;}
    bool InsideHut() const {return bInsideHut;}
    int32 GetPestFaceId() const;
    float GetMaxHealth() const { return MaxHealth; }
    void ResumeRaceLap(float Remaining,int Leaks)
    {
        Health=FMath::Min(MaxHealth,Remaining+(Leaks<=4?MaxHealth*.10f:0.f));
        Armor-=10.f*FMath::Min(Leaks,19);
    }
    float GetCurrentHealth() const { return Health; }
    int32 GetGoldReward() const { return GoldReward; }
    int32 GetLeakPoints() const { return LeakPoints; }
    float GetArmor() const { return Armor - AuraPenalty - HitPenalty - HoldPenalty; }
    void ApplyPoison(ASeedSporeTower* Source, float Rate, float Seconds, bool Stack);
    void ReduceArmor(float Amount, float Seconds, bool Hold,ASeedSporeTower* Source=nullptr);
    const FString& GetArmorType() const { return ArmorType; }
    const FString& GetTargetedAs() const { return TargetedAs; }

protected:
    virtual void Tick(float DeltaSeconds) override;

private:
    friend class ASeedSporeDefenseController;
    bool bLessonPreview=false;
    bool bDamageTarget=false;
    void Die(bool bLeaked);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> MeshComponent;

    TArray<FVector> Route;
    int32 NextWaypoint = 1;
    int32 NextCheckpoint = 1;
    void AdvanceCombat(float DeltaSeconds, TConstArrayView<ASeedSporeTower*> AuraSources={});
    float Health = 1.0f;
    float MaxHealth = 1.0f;
    float SpeedFactor = 1.f;
    friend class ASeedSporeDefenseGameMode;
    struct FPoison { TWeakObjectPtr<ASeedSporeTower> Source; float Rate, Left; };
    TArray<FPoison> Poisons;
    struct FSlowState { float Left=0; TWeakObjectPtr<ASeedSporeTower> Owner; };
    TMap<float,FSlowState> Slows;
    TWeakObjectPtr<ASeedSporeTower> HitOwner,HoldOwner,ArmorEmitter,SlowEmitter;
    float AuraSlow=0;
    struct FRecentArea { TWeakObjectPtr<ASeedSporeTower> Owner; FName Kind; float Amount; double Until; };
    TArray<FRecentArea,TInlineAllocator<2>> RecentAreas;
    float AuraPenalty=0, HitPenalty=0, HitLeft=0, HoldPenalty=0, HoldLeft=0;
    void UpdateEffects(float DeltaSeconds, TConstArrayView<ASeedSporeTower*> AuraSources={});
    friend class ASeedSporeTower;
    FString UnitCode;
    float Acquisition=500;
    TWeakObjectPtr<ASeedSporeTower> VenomOwner, FlameOwner;
    float VenomLeft=0, VenomTick=0, VenomPower=0, VenomInterval=2;
    float FlameLeft=0, FlamePower=0, FlameRadius=0;
    int FlameCount=0;
    bool bFlying = false;
    int32 PestKind=0;
    int32 PestIndex=0;
    FVector LastTravel=FVector::ZeroVector;
    FVector PoseOffset=FVector::ZeroVector;
    FVector VisualShift=FVector::ZeroVector;
    double PassageScale=1.;
    bool bInsideHut=false;
    float PestTime=0, NextChirp=0;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMeshComponent>> PestPieces;
    bool BuildPest(int32 Index);
    void PosePest();
    float MoveSpeed = 200.0f;
    float Armor = 0.0f;
    int32 GoldReward = 0;
    int32 LeakPoints = 1;
    FString ArmorType = TEXT("normal");
    FString TargetedAs = TEXT("ground");
    bool bAlive = true;
    FTransform FallPose;
    float FallTime=0.f, FallLength=0.f;
};

UCLASS()
class SEEDSANDSPORES_API ASeedSporeTower : public AActor
{
    GENERATED_BODY()

public:
    ASeedSporeTower();

    void InitializeTower(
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
        const FString& InTargets);
    void ConfigureAbilities(const USeedSporeDataSubsystem& Data, const FJsonObject& Record);
    const FString& GetScientificName() const { return BotanicalScientificName; }
    bool FocusEnemy(ASeedSporeCreep* Enemy);
    ASeedSporeCreep* FocusedEnemy() const {return FocusTarget.Get();}
    float GetRange() const { return Range; }
    float GetBeamTime() const { return BeamTime; }
    const FVector& GetLastImpact() const { return LastImpact; }
    void InheritKills(int32 Count){ Kills+=Count; }
    int32 GetKills() const { return Kills; }
    static constexpr int32 XPPerLevel=10;
    static constexpr int32 MaxPlantLevel=13;
    float GrowthTime=-10;
    int32 PlantLevel() const {return FMath::Min(MaxPlantLevel,1+Kills/XPPerLevel);}
    int32 BloomLevel() const {return BloomStage;}
    bool IsSpore() const {return bSpore;}
    bool IsHybrid() const {return bHybrid;}
    float CrownWidth() const {return VisualWidth;}
    float CrownHeight() const {return VisualHeight;}
    int32 GrowthTier() const {return Tier;}
    FLinearColor PollenColor() const {return Pollen;}
    float ShootHeight() const {return MuzzleHeight;}
    FVector ShotOrigin() const;
    FVector CrownPoint(FVector Local) const;
    float BlastRadius() const {return FMath::Max3(Splash,HalfSplash,QuarterSplash);}
    float HeatRadius() const {return BurningNow>0?BurnRange:0;}
    UStaticMeshComponent* FlightCrown() const {return MeshComponent.Get();}
    FVector StemBase() const {return GetActorTransform().TransformPosition(RestOffset);}
    float RollCueUntil=-1.f;
    float RollLift=0.f;
    float KeepAge=-1.f;
    void PresentSeed(FVector Offset,float Scale,float Twist,float Pitch=0.f);
    float BloomRemaining() const {return BloomTime;}
    UStaticMeshComponent* GetKernel() const {return Kernel.Get();}
    const FString& GetTowerId() const { return TowerId; }
    const FString& GetBotanicalDisplayName() const { return BotanicalDisplayName; }

protected:
    virtual void Tick(float DeltaSeconds) override;

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> MeshComponent;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Botanical Identity", meta = (AllowPrivateAccess = "true"))
    FString BotanicalDisplayName;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Botanical Identity", meta = (AllowPrivateAccess = "true"))
    FString BotanicalScientificName;

    FString TowerId;
    TWeakObjectPtr<ASeedSporeCreep> FocusTarget;
    float Damage = 1.0f;
    int32 DamageDice = 0;
    int32 DamageSides = 0;
    bool bAttackEnabled = true;
    float Cooldown = 1.0f;
    float Range = 500.0f;
    float TimeUntilAttack = 0.0f;
    FString AttackType;
    FString Targets;
    struct FSeedImpact
    {
        TWeakObjectPtr<ASeedSporeCreep> Enemy;
        float Delay;
        float Power;
        float Factor;
        float Duration;
        bool Primary;
    };
    TArray<FSeedImpact> Pending;
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMesh> AttackMesh;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> FragmentMesh;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> AttackParts;
    TArray<FTransform> Heads, Fragments, Flames;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Wick;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Rime;
    void AnimateElements();
    struct FPetalShot
    {
        TWeakObjectPtr<ASeedSporeCreep> Target;
        FVector Origin, Contact;
        float Age;
        int32 Lane;
    };
    TArray<FPetalShot> Volley;
    FVector ReleasePoint=FVector::ZeroVector;
    void SubmitPetals(int32 Slot,UStaticMesh* Shape,TArray<FTransform>& Batch);
    FName AttackStyle;
    // Atlas rows in Tools/splash_film.py, three rows per take.
    enum class ESplash : uint8 { Berry, Ice, Fire, Sap, Bloom };
    ESplash SplashKind=ESplash::Bloom;
    struct FSplashTrace { FVector Point; ESplash Kind; double Start, Duration, Radius; };
    TArray<FSplashTrace> Splashes;
    float AttackAge=1.f, VoicePitch=1.f;
    int32 Pattern=0;
    FName BurstForm;
    int32 BurstCount=0;
    void SetBotanicalAttack(const FString& Family);
    void AnimateBotanicalAttack(float Delta);
public:
    void BeginBotanicalAttack(FVector Contact);
    FName BotanicalStyle() const {return AttackStyle;}
    bool HasAttackArt() const {return AttackMesh!=nullptr && FragmentMesh!=nullptr;}
private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Kernel;
    FVector KernelScale=FVector::OneVector;
    float MuzzleHeight=108;
    FVector LocalLip=FVector::ZeroVector;
    float BurningNow=0;
    FName ImpactVoice;
    int32 Tier=0, BloomStage=0;
    float VisualWidth=115, VisualHeight=140;
    FVector RestOffset=FVector::ZeroVector;
    UPROPERTY(Transient) TObjectPtr<UInstancedStaticMeshComponent> RingStones;
    void PoseRingStones(double Time, bool Create);
    uint64 LastSwayFrame=0;
    float SwayRate=1, SwayDegrees=1, Bounce=0;
    FLinearColor Pollen=FLinearColor::White;
    bool bHybrid=false, bSpore=false;
    FVector AimDirection=FVector::ForwardVector;
    FVector RestScale=FVector::OneVector;
    friend class ASeedSporeDefenseHUD;
    FVector TransplantFrom=FVector::ZeroVector;
    double TransplantAt=-10;
    bool LandingDue=false;
    friend class ASeedSporeDefenseController;
    bool bLessonPreview=false;
    bool InSeedFlight=false;
    float BloomTime=0;
    float BeamTime = 0.f;
    FVector LastImpact = FVector::ZeroVector;
    int32 Kills = 0;
    float SlowFactor = 1.f;
    float SlowSeconds = 0.f;
    struct FCritical { float Chance, Scale; };
    TArray<FCritical> Criticals;
    float Splash = 0.f;
    float BurnPerSecond = 0.f;
    float BurnRange = 0.f;
    float PulseTimer = 0.f;
    void AdvanceCombat(float DeltaSeconds, TConstArrayView<ASeedSporeCreep*> TargetsInPlay={}, TConstArrayView<ASeedSporeTower*> Sources={});
    friend class ASeedSporeCreep;
    friend class ASeedSporeDefenseGameMode;
    struct FGardenAura { float Radius, Damage, Speed, Armor, Slow; FString Filter; };
    TArray<FGardenAura> Auras;
    float PoisonRate=0, ArmorPenalty=0, ArmorSeconds=0;
    bool bStackPoison=false;
    float HalfSplash=0, QuarterSplash=0;
    FString SplashTargets;
    int32 MaxTargets = 1;
    float ExtraPower=0, ExtraRadius=0;
    float SplashScale(float Distance, const FString& Target) const;
    float Mana=0,MaxMana=0,ManaRegen=0,Haste=0;
    void Trigger(ASeedSporeCreep* Target, int Roll);
    void Cast(const FString& Id, ASeedSporeCreep* Target, int Level);
    void SpellDamage(ASeedSporeCreep* Victim,float Power,FName Area=NAME_None);
    void Mark(const FString& Effect, FVector Point, FLinearColor Tint, float Radius=0);
    void UpdateRank();
    int LastRank=-1;
    FString BurnId;
public:
    struct FStats
    {
        float Speed=0,Boost=0,Interval=0,Low=0,High=0;
        FString Target,Type;
        float BaseLow=0,BaseHigh=0,BaseRate=0,DamageAura=0,SpeedAura=0,HasteLeft=0;
        // Used only while drawing the live card, never stored between frames.
        ASeedSporeTower* DamageSource=nullptr;
        ASeedSporeTower* SpeedSource=nullptr;
    };
    FStats CombatStats(bool SignalAura=false) const;
    FStats StatsFromSources(bool SignalAura,TConstArrayView<ASeedSporeTower*> Sources) const;
    FString TraitText() const;
    static FString Signature(const FString& Id);
    double DamageDealt=0;
    float ManaFraction() const {return MaxMana>0?Mana/MaxMana:-1.f;}
    float Recharge() const {return FMath::Clamp(TimeUntilAttack/FMath::Max(.01f,LastInterval),0.f,1.f);}
    float LastInterval=1;
    FVector EffectCenter=FVector::ZeroVector;
    FLinearColor EffectColor=FLinearColor::White;
    TArray<FVector> Arcs;
    FString EffectText;
    float EffectAge=1, EffectRadius=0;
    float PetalPulse=0;
    FLinearColor PetalHue=FLinearColor::White;
    bool IsFiring() const {return bAttackEnabled;}
};
