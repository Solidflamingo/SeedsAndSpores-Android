#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SeedSporeDataSubsystem.generated.h"

class FJsonObject;
class FJsonValue;

UCLASS()
class SEEDSANDSPORES_API USeedSporeDataSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;

    bool LoadFromFile(const FString& FilePath, FString& OutError);

    TArray<FString> GetTowerIds() const {TArray<FString> Keys; Towers.GetKeys(Keys);return Keys;}
    int32 GetTowerCount() const { return Towers.Num(); }
    int32 GetWaveCount() const { return Waves.Num(); }
    int32 GetRecipeCount() const { return Recipes.Num(); }
    int32 GetRouteCount() const { return Routes.Num(); }
    int32 GetQualityLevelCount() const;
    int32 GetExtraChanceLevelCount() const;
    int32 GetUpgradeLinkCount() const;
    int32 GetTestCount() const;
    int32 GetClassicFinalWave() const;
    int32 GetFinalWaveForMode(const FString& ModeName) const;

    static bool IsSporeRecord(const FJsonObject& Record);
    const FJsonObject* FindTowerRecord(const FString& TowerId) const;
    const FJsonObject* FindAbilityOverride(const FString& AbilityId) const;
    const FJsonObject* FindTowerRawOverride(const FString& TowerId) const;
    const FJsonObject* GetQualityLevelRecord(int32 Index) const;
    const FJsonObject* GetExtraChanceRecord(int32 Index) const;
    const FJsonObject* GetUpgradeLinkRecord(int32 Index) const;
    const FJsonObject* GetTestRecord(int32 Index) const;
    bool TryGetTowerDisplayName(const FString& TowerId, FString& OutDisplayName) const;
    bool TryGetTowerScientificName(const FString& TowerId, FString& OutScientificName) const;
    bool TryGetTowerMeshAssetName(const FString& TowerId, FString& OutAssetName) const;
    bool TryGetTowerGoldCost(const FString& TowerId, int32& OutGoldCost) const;
    bool TryGetDamageMultiplier(const FString& AttackType, const FString& ArmorType, float& OutMultiplier) const;
    bool TryGetDifficultyArmorBonus(
        const FString& Difficulty,
        const FString& ModeName,
        int32 WaveNumber,
        float& OutArmorBonus) const;
    bool TryGetExtraChanceUpgradeCost(int32& OutGoldCost) const;
    const FJsonObject* GetWaveRecord(int32 Index) const;
    const FJsonObject* GetRecipeRecord(int32 Index) const;
    const FJsonObject* GetRouteRecord(int32 Index) const;
    const FString* PreviousSeed(const FString& Id) const {return PairMerges.FindKey(Id);}
    bool TryResolveEqualMerge(const FString& SourceTowerId, int32 TowerCount, FString& OutTargetId) const;

private:
    bool LoadBundledData(FString& OutError);

    TSharedPtr<FJsonObject> Root;
    TMap<FString, TSharedPtr<FJsonObject>> Towers;
    TMap<FString, FString> TowerDisplayNames;
    TMap<FString, FString> TowerScientificNames;
    TMap<FString, FString> TowerMeshAssetNames;
    TMap<FString, FString> FamilyMeshAssetNames;
    FString DefaultTowerMeshAssetName;
    TMap<FString, FString> PairMerges;
    TMap<FString, FString> FourMerges;
    TArray<TSharedPtr<FJsonValue>> Waves;
    TArray<TSharedPtr<FJsonValue>> Recipes;
    TArray<TSharedPtr<FJsonValue>> Routes;
};
