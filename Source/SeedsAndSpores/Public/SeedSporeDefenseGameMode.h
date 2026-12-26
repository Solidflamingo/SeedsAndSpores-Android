#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SeedSporeDefenseGameMode.generated.h"

class ASeedSporeCreep;
class ASeedSporeTower;
class FJsonObject;
class USeedSporeDataSubsystem;

UCLASS()
class SEEDSANDSPORES_API ASeedSporeDefenseGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    int32 DowngradePrice(ASeedSporeTower* Plant) const;
    bool DowngradeSeed(ASeedSporeTower* Plant);
    bool CanMerge(ASeedSporeTower* Plant,int32 Count,FString& Output) const;
    bool MatchRecipe(ASeedSporeTower* Plant,int32 Index,TArray<ASeedSporeTower*>& Used,FString& Output,bool PreviewDraft=false) const;
    TArray<int32> MatchingRecipes(ASeedSporeTower* Plant) const;
    void Keep(ASeedSporeTower* Choice,bool Combined=false);
    bool Combine(ASeedSporeTower* Choice);
    TArray<TWeakObjectPtr<class AStaticMeshActor>> Flags;
    void DressLane();
    void RattleHut(int32 Checkpoint);
    TMap<int32,double> HutPulses;
    void RefreshPath();
    TSet<FIntPoint> Rim;
    TSet<FIntPoint> NoPlant;
    TSet<FVector> PavedTiles;
    void SeatSpore(ASeedSporeTower* Plant) const;
    bool FullGrove() const {return ActiveRoutePlayer==1 && ModeName==TEXT("Classic");}
    FVector HutCenter(int Index) const;
    double HutYaw(int Index) const;
    double VisualStepAlpha() const { return FMath::Clamp(CombatRemainder*60.,0.,1.); }
    static constexpr int32 RaceFinish=40;
    static constexpr int32 RaceInterval=8;
    static constexpr int32 RaceSeats=8;
    const FJsonObject* RaceUnit(int N) const { return RaceBoss(N)?RaceUnits.FindRef(N).Get():nullptr; }
    int RaceLeaks=0;
    bool IsGardenRace() const { return bGardenRace; }
    bool RaceBoss(int N) const { return bGardenRace && N>0 && N<=RaceFinish && N%RaceInterval==0; }
    float RaceHealth(int N,int Count) const
    {
        return RaceBoss(N)?FMath::Max(1,Count)*(1.f+.05f*(N/RaceInterval)):1.f;
    }
    void StartGardenRace();
    void ConfigureRace()
    {
        bGardenRace=true;
        bCombinedGarden=false;
        FinalWave=RaceFinish;
        CombatSpeed=4;
        DifficultyName=TEXT("Easy");
        PendingTest=INDEX_NONE;
    }
    int32 CombatSpeed=1;
    int32 PlaySpeed() const { return bGardenRace?4:CombatSpeed; }
    void CycleSpeed() { if(bGardenRace)return; if((!bIntermission || Coach==ECoach::Speed) && !bGameOver) CombatSpeed=CombatSpeed>=16?1:CombatSpeed*2; }
    FBox GardenBounds=FBox(ForceInit);
    FBox SceneryBounds=FBox(ForceInit);
    int AnimalCount=-1;
    float HeartChangedAt=-10.f;
    int HeartDelta=0;
    FVector HeartBase=FVector::ZeroVector;
    UPROPERTY(Transient)
    TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Scenery;
    UPROPERTY(Transient)
    TObjectPtr<UInstancedStaticMeshComponent> PlantShade;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UInstancedStaticMeshComponent>> RarityRims;
    bool RefreshShadows=false;
    void RefreshPlantShadows();
    void MakeRock(ASeedSporeTower* Plant);
    void RemoveRock(FVector Location);
    bool FindPath(TArray<FVector>& Out,const FVector* Extra=nullptr, const ASeedSporeCreep* Walker=nullptr,const ASeedSporeTower* Moving=nullptr, TConstArrayView<FVector> Planned={}) const;
    bool MovePlant(ASeedSporeTower* Tower,FVector To,FString& Problem,bool Commit);
    TArray<TWeakObjectPtr<ASeedSporeTower>> Draft;
    TArray<TWeakObjectPtr<class AStaticMeshActor>> Rocks;
    TArray<TWeakObjectPtr<class UStaticMeshComponent>> HedgeLeaves;
    FVector ViewCentre=FVector::ZeroVector;
    double AnimationRadius=1.e30;
    bool InAnimationView(const FVector& Point) const
    {
        return FMath::Abs(Point.X-ViewCentre.X)<=AnimationRadius && FMath::Abs(Point.Y-ViewCentre.Y)<=AnimationRadius;
    }
    double NextWind=0;
    struct FHedgeBud
    {
        TWeakObjectPtr<UStaticMeshComponent> Mesh;
        FVector Site,FullScale;
        double Start;
    };
    TArray<FHedgeBud> HedgeBuds;
    struct FBrush { double At; FVector Side; };
    TMap<TWeakObjectPtr<UStaticMeshComponent>, FBrush> Brushed;
    FVector PreviousBoots=FVector::ZeroVector;
    TArray<FVector> Ground;
    ASeedSporeDefenseGameMode();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    bool CanPlaceTower(const FString& TowerId, const FVector& Location, FString& Reason, TConstArrayView<FVector> Planned={}) const;
    bool TryPlaceTower(const FString& TowerId, const FVector& Location);
    bool CanSwap(ASeedSporeTower* Tower) const;
    void Swap(ASeedSporeTower* Tower,FVector Where);
    void BuyLife();
    void CycleChance(int32 Direction);
    void ArmChance();
    FString ChanceTarget() const;
    int32 ChancePrice() const {return 175;}
    bool ChanceUsed() const {return bUsedExtraChance;}
    FString ChanceArmed() const {return Armed;}
    int32 ChanceIndex=0;
    FString Armed;
    bool UpgradeGemQuality();
    bool UpgradeExtraChance();
    bool TryMergePlacedTowers(ASeedSporeTower* SelectedTower, int32 TowerCount);
    bool TryUpgradePlacedTower(ASeedSporeTower* SelectedTower, int32 ChoiceIndex);
    void CycleMode();
    void CycleDifficulty();
    void CycleRoute();
    void SelectNextRecipe(int32 Direction);
    void RequestNextWave();
    void RestartGrove();
    bool InBuildPhase() const { return bIntermission && !bGameOver; }
    bool bSchool=false;
    // The bookends use normal combat on a temporary board, outside the five lessons.
    int32 ExhibitionWave=0;
    int32 TeachingRoll=0;
    void NextTeachingRoll();
    void DemonstrateGrove();
    void StopDemoBugs();
    void StartExhibition(bool Welcome);
    void DemonstrateDefence();
    void LeaveWelcome();
    bool QuickGuide=false, WaitingForGarden=false;
    uint8 ViewedTips=0;
    enum class ECoach : uint8 { Off, PickPlant, Stats, AwaitClear, Speed, PickHedge, Remove, Farewell };
    ECoach Coach=ECoach::Off;
    TWeakObjectPtr<ASeedSporeTower> CoachPlant;
    TWeakObjectPtr<AStaticMeshActor> CoachHedge;
    void FinishCoach();
    bool WaveReady=false;
    int32 PendingTest=INDEX_NONE;
    bool CanBeginDefense() const {return WaveReady && InBuildPhase() && (Coach==ECoach::Off && (!WaitingForGarden || (ViewedTips&56)==56));}
    void BeginDefense();
    int32 GetRollsLeft() const { return RollsLeft; }
    const TArray<FVector>& GetActiveRoute() const { return ActiveRoute; }
    FVector SidewinderCrossing() const
    {
        return FVector(ActiveRoute[1].X,ActiveRoute[4].Y,ActiveRoute[1].Z);
    }
    float GetTowerRange(const FString& TowerId) const;
    struct FWeapon
    {
        float Base=0, Dice=0, Sides=0, Interval=1, Range=0;
        FString Type, Targets;
        bool Enabled=true;
    };
    bool ReadWeapon(const FString& TowerId,FWeapon& Out) const;
    void AwardTestThreshold(ASeedSporeCreep* Creep);
    void NotifyCreepDefeated(ASeedSporeCreep* Creep);
    void NotifyCreepLeaked(ASeedSporeCreep* Creep);
    float CalculateTowerDamage(float BaseDamage, const FString& AttackType, const FString& ArmorType, float Armor) const;

    int32 GetCurrentWave() const { return CurrentWaveNumber; }
    int32 GetLives() const { return Lives; }
    int32 GetGold() const { return Gold; }
    void AwardCombatGold(int32 Amount) { if(ExhibitionWave)return; Gold+=Amount; GoldEarnedTotal+=Amount; }
    double RoundDamage=0,RunDamage=0;
    int32 BugsDefeated=0,ClearedWaves=0;
    static constexpr float IntroSeconds=3.f;
    float IntroLeft=0;
    static constexpr float BossShot=2.65f;
    static constexpr float BossCard=5.65f;
    static constexpr float BankDuration=1.32f;
    float BankLeft=0, BossWide=0;
    double BankedDamage=0;
    FVector BossFocus=FVector::ZeroVector;
    TWeakObjectPtr<ASeedSporeCreep> EnteringBoss;
    FString IntroTip;
    void BeginWaveIntro();
    int32 EnemiesLeft() const { return ActiveCreeps+CreepsToSpawn; }
    const FJsonObject* DisplayWaveUnit() const;
    bool LastBugSpawned() const { return !InBuildPhase() && CreepsToSpawn==0; }
    const FJsonObject* CavernUnit(int& Number,bool& Test) const;
    bool AirWave() const;
    int32 GetGoldEarnedTotal() const { return GoldEarnedTotal; }
    int32 GetActiveCreepCount() const { return ActiveCreeps; }
    bool IsGameOver() const { return bGameOver; }
    bool IsTestWave() const { return bTestWave; }
    bool HasWon() const { return bWon; }
    int GradePercent(int Level,int Grade) const;
    int32 GetQualityLevel() const { return QualityLevel; }
    int32 GetExtraChanceLevel() const { return ExtraChanceLevel; }
    int32 GetActiveRoutePlayer() const { return ActiveRoutePlayer; }
    const FString& GetModeName() const { return ModeName; }
    const FString& GetDifficultyName() const { return DifficultyName; }
    const FString& GetLastActionMessage() const { return LastActionMessage; }
    FString GetTowerDisplayName(const FString& TowerId) const;
    FString GetCurrentRecipeLabel() const;
    FString GetCurrentRecipeIngredients() const;
    int32 GetCurrentRecipeIndex() const { return CurrentRecipeIndex; }
    int32 GetFinalWave() const { return bCombinedGarden?FMath::Max(50,CurrentWaveNumber+8):FinalWave; }
    int32 WaveTemplate(int32 N) const { return bCombinedGarden && N>50 ? 43+(N-51)%8 : N; }
    // The original Easy armour table is the playtest baseline at every HP setting.
    enum class EGardenTier : uint8 { Easy, Medium };
    void StartGarden(EGardenTier Tier=EGardenTier::Easy)
    {
        bGardenRace=false;
        bCombinedGarden=true;
        GardenTier=Tier;
        DifficultyName=TEXT("Easy");
        FinalWave=50;
    }
    FString GardenDifficultyLabel() const
    {
        if(bGardenRace)return TEXT("Race");
        if(!bCombinedGarden)return DifficultyName;
        return GardenTier==EGardenTier::Medium?TEXT("Medium"):TEXT("Easy");
    }
    float EnemyHealthScale(bool Test,int Wave=0) const
    {
        if(Test)return 1.f;
        const bool EasySolo=bCombinedGarden && GardenTier==EGardenTier::Easy;
        const float WaveScale=Wave==34?.70f:(EasySolo && Wave==14?.85f:1.f);
        return (EasySolo?.85f:1.f)*WaveScale;
    }
    bool AcceptsTest(const FString& Schedule) const { return !bGardenRace && (Schedule==ModeName || (bCombinedGarden && Schedule==TEXT("Race"))); }
    USeedSporeDataSubsystem* GetReferenceData() const { return DataSubsystem.Get(); }
    int32 GetQualityUpgradeCost() const;
    int32 GetExtraChanceUpgradeCost() const;
    TArray<FString> GetUpgradeTargets(const FString& TowerId) const;
    int32 GetUpgradeCost(const FString& TowerId, const FString& TargetId) const;

#if !UE_BUILD_SHIPPING
    void PreviewCast(FVector Center,int32 Sheet=-1);
    ASeedSporeTower* PreviewMaze();
    int32 CastSheet=-1;
    FVector CastCenter=FVector::ZeroVector;
    TArray<TWeakObjectPtr<ASeedSporeTower>> CastPlants;
#endif
#if !UE_BUILD_SHIPPING
    void EndReviewRun(){CurrentWaveNumber=17;ClearedWaves=16;BugsDefeated=126;RunDamage=54321;Lives=0;bGameOver=true;}
    void VisitCheckStart(){ RollsLeft=0; WaveReady=true; StartNextWave(); }
    bool SetReviewPlant(ASeedSporeTower* Plant,const FString& Id){return InitializeTowerFromRecord(Plant,Id);}
#endif
private:
    void CombatBatch(float Seconds);
    UPROPERTY(Transient)
    TArray<TObjectPtr<class UStaticMeshComponent>> Woodland;
    UPROPERTY(Transient)
    TMap<int32,TObjectPtr<UStaticMeshComponent>> ChangingPets;
    UPROPERTY(Transient)
    TObjectPtr<class UMaterialInterface> AnimalFade;
    double PetTime[50]{};
    double NextCall=0, NextGroveFrame=0;
    int LastCall=INDEX_NONE;
    bool ShowingDemo=false;
    FRandomStream Wildlife{19477};
    void PrepareSanctuary();
    void UpdateSanctuary(const class ASeedSporeDefenseController* Viewer,float Width);
    void AuditGarden();
    bool LoadRoutes(USeedSporeDataSubsystem* Data);
    void FitArenaBoard();
    void PrepareRound();
    void ResetRun();
    void ClearBeds();
    void PlantExhibition(bool Welcome);
    void AddExhibitionBug(int32 Waypoint);
    int32 ExhibitionCursor=0;
    TArray<int32> ExhibitionChecks;
    friend class ASeedSporeDefenseController;
    bool InitializeTowerFromRecord(ASeedSporeTower* Tower, const FString& TowerId);
    bool RollTowerId(FString& OutTowerId, bool& bBonusHit, int32 ForcedRoll = 0, int32 PromotionRoll = 799);
    void SelectRoute(int32 PlayerNumber);
    void StartNextWave();
    void StartTestWave(int32 TestIndex);
    void SpawnWaveCreep();
    void FinishWaveIfReady();

    TArray<FVector> ActiveRoute;
    TArray<FVector> MineLocations;
    TMap<int32, TArray<FVector>> RoutesByPlayer;

    TWeakObjectPtr<USeedSporeDataSubsystem> DataSubsystem;
    TSharedPtr<FJsonObject> CurrentUnitData;
    FString ModeName = TEXT("Classic");
    FString DifficultyName = TEXT("Normal");
    FString LastActionMessage;

    int32 RollsLeft = 0;
    bool bUsedExtraChance = false;
    const FJsonObject* NextRegularUnit() const;
    int32 CurrentWaveIndex = INDEX_NONE;
    int32 CurrentWaveNumber = 0;
    int32 CreepsToSpawn = 0;
    int32 ActiveCreeps = 0;
    int32 Lives = 25;
    int32 Gold = 0;
    int32 GoldEarnedTotal = 0;
    bool bGardenRace=false;
    bool bCombinedGarden=false;
    TMap<int,TSharedPtr<FJsonObject>> RaceUnits;
    int RacePack=1;
    float ReturningBossHP=0;
    EGardenTier GardenTier=EGardenTier::Easy;
    int32 FinalWave = 0;
    int32 QualityLevel = 0;
    int32 ExtraChanceLevel = 0;
    int32 ActiveRoutePlayer = 1;
    int32 CurrentTestIndex = INDEX_NONE;
    int32 CurrentRecipeIndex = INDEX_NONE;
    float SpawnInterval = 1.5f;
    float SpawnTimer = 0.0f;
    bool bIntermission = false;
    double CombatRemainder=0;
    void AdvanceWave(float DeltaSeconds);
    bool bTestWave = false;
    bool bGameOver = false;
    bool bWon = false;
};
