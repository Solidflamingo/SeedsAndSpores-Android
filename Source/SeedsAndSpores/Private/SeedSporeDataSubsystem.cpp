#include "SeedSporeDataSubsystem.h"
#include "SeedSporeGrades.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
    bool ReadObjectMap(const TSharedPtr<FJsonObject>& Parent, const FString& FieldName, TMap<FString, FString>& OutMap)
    {
        const TSharedPtr<FJsonObject>* ObjectField = nullptr;
        if (!Parent.IsValid() || !Parent->TryGetObjectField(FieldName, ObjectField) || ObjectField == nullptr || !ObjectField->IsValid())
        {
            return false;
        }

        for (const TPair<FString, TSharedPtr<FJsonValue>> Entry : (*ObjectField)->Values)
        {
            FString TargetId;
            if (Entry.Value.IsValid() && Entry.Value->TryGetString(TargetId))
            {
                OutMap.Add(Entry.Key, TargetId);
            }
        }

        return true;
    }

    const FJsonObject* GetObjectAt(const TArray<TSharedPtr<FJsonValue>>& Values, int32 Index)
    {
        if (!Values.IsValidIndex(Index) || !Values[Index].IsValid())
        {
            return nullptr;
        }

        const TSharedPtr<FJsonObject>* Object = nullptr;
        return Values[Index]->TryGetObject(Object) && Object != nullptr && Object->IsValid() ? Object->Get() : nullptr;
    }

    bool BuildBotanicalDisplayNames(
        const TMap<FString, TSharedPtr<FJsonObject>>& TowerRecords,
        const FJsonObject& DisplayData,
        TMap<FString, FString>& OutDisplayNames,
        TMap<FString, FString>& OutScientificNames,
        TMap<FString, FString>& OutMeshAssetNames,
        TMap<FString, FString>& OutFamilyMeshAssetNames,
        FString& OutDefaultMeshAssetName,
        FString& OutError)
    {
        const TSharedPtr<FJsonObject>* Families = nullptr;
        const TSharedPtr<FJsonObject>* SpecialTowers = nullptr;
        const TSharedPtr<FJsonObject>* MeshAssets = nullptr;
        const TSharedPtr<FJsonObject>* FamilyMeshAssets = nullptr;
        if (!DisplayData.TryGetStringField(TEXT("default_mesh_asset"), OutDefaultMeshAssetName) ||
            OutDefaultMeshAssetName.IsEmpty())
        {
            OutError = TEXT("Botanical display data is missing the default tower mesh.");
            return false;
        }
        if (!DisplayData.TryGetObjectField(TEXT("families"), Families) || Families == nullptr || !Families->IsValid() ||
            !DisplayData.TryGetObjectField(TEXT("towers"), SpecialTowers) || SpecialTowers == nullptr || !SpecialTowers->IsValid() ||
            !DisplayData.TryGetObjectField(TEXT("mesh_assets"), MeshAssets) || MeshAssets == nullptr || !MeshAssets->IsValid() ||
            !DisplayData.TryGetObjectField(TEXT("family_mesh_assets"), FamilyMeshAssets) ||
            FamilyMeshAssets == nullptr || !FamilyMeshAssets->IsValid())
        {
            OutError = TEXT("Botanical display data is missing families, towers, or mesh asset mappings.");
            return false;
        }

        for (const TPair<FString, TSharedPtr<FJsonObject>>& TowerEntry : TowerRecords)
        {
            const FString& TowerId = TowerEntry.Key;
            const TSharedPtr<FJsonObject>& TowerRecord = TowerEntry.Value;
            FString FamilyName;
            FString Grade;
            TowerRecord->TryGetStringField(TEXT("family"), FamilyName);
            TowerRecord->TryGetStringField(TEXT("grade"), Grade);

            FString DisplayName;
            FString ScientificName;
            if (!FamilyName.IsEmpty())
            {
                const TSharedPtr<FJsonObject>* Family = nullptr;
                if (!(*Families)->TryGetObjectField(FamilyName, Family) ||
                    Family == nullptr ||
                    !Family->IsValid() ||
                    !(*Family)->TryGetStringField(TEXT("display_name"), DisplayName) ||
                    !(*Family)->TryGetStringField(TEXT("scientific_name"), ScientificName) ||
                    Grade.IsEmpty())
                {
                    OutError = FString::Printf(TEXT("Botanical display data is incomplete for tower %s."), *TowerId);
                    return false;
                }

                const int32 Tier=SeedSporeGrades::Keys.IndexOfByKey(Grade);
                if (!SeedSporeGrades::Labels.IsValidIndex(Tier))
                {
                    OutError=FString::Printf(TEXT("Unknown grade for %s"),*TowerId);
                    return false;
                }
                DisplayName=SeedSporeGrades::Labels[Tier]+TEXT(" ")+DisplayName+TEXT(" Seed");
            }
            else
            {
                const TSharedPtr<FJsonObject>* TowerDisplay = nullptr;
                if (!(*SpecialTowers)->TryGetObjectField(TowerId, TowerDisplay) ||
                    TowerDisplay == nullptr ||
                    !TowerDisplay->IsValid() ||
                    !(*TowerDisplay)->TryGetStringField(TEXT("display_name"), DisplayName) || DisplayName.IsEmpty())
                {
                    OutError = FString::Printf(TEXT("Botanical display name is missing for tower %s."), *TowerId);
                    return false;
                }

                if ((*TowerDisplay)->HasField(TEXT("scientific_name")) &&
                    !(*TowerDisplay)->TryGetStringField(TEXT("scientific_name"), ScientificName))
                {
                    OutError = FString::Printf(TEXT("Botanical scientific name is invalid for tower %s."), *TowerId);
                    return false;
                }
            }

            static const TMap<FString, FString> Titles = {
                {TEXT("h02U"), TEXT("Ancient")}, {TEXT("h05E"), TEXT("Solar")},
                {TEXT("h04Y"), TEXT("Royal")}, {TEXT("h02W"), TEXT("Sacred")},
                {TEXT("h02L"), TEXT("Cascading")}, {TEXT("h02P"), TEXT("Grand")},
                {TEXT("h02O"), TEXT("Frosted")}
            };
            if (const auto* Title = Titles.Find(TowerId))
            {
                DisplayName = *Title + TEXT(" ") + DisplayName;
            }
            if (USeedSporeDataSubsystem::IsSporeRecord(*TowerRecord))
                DisplayName += TEXT(" Spore");
            OutDisplayNames.Add(TowerId, DisplayName);
            if (!ScientificName.IsEmpty())
            {
                OutScientificNames.Add(TowerId, ScientificName);
            }
        }

        for (const TPair<FString, TSharedPtr<FJsonValue>> TowerEntry : (*SpecialTowers)->Values)
        {
            const TSharedPtr<FJsonObject>* TowerRecord = TowerRecords.Find(TowerEntry.Key);
            FString FamilyName;
            if (TowerRecord == nullptr || !TowerRecord->IsValid() ||
                (*TowerRecord)->TryGetStringField(TEXT("family"), FamilyName) && !FamilyName.IsEmpty())
            {
                OutError = FString::Printf(TEXT("Botanical display data contains an invalid tower entry %s."), *TowerEntry.Key);
                return false;
            }
        }

        for (const TPair<FString, TSharedPtr<FJsonValue>> MeshEntry : (*MeshAssets)->Values)
        {
            FString AssetName;
            if (!TowerRecords.Contains(MeshEntry.Key) ||
                !MeshEntry.Value.IsValid() ||
                !MeshEntry.Value->TryGetString(AssetName) ||
                AssetName.IsEmpty())
            {
                OutError = FString::Printf(TEXT("Botanical mesh asset mapping is invalid for tower %s."), *MeshEntry.Key);
                return false;
            }
            OutMeshAssetNames.Add(MeshEntry.Key, AssetName);
        }

        for (const TPair<FString, TSharedPtr<FJsonValue>> MeshEntry : (*FamilyMeshAssets)->Values)
        {
            FString AssetName;
            if (!(*Families)->HasField(MeshEntry.Key) ||
                !MeshEntry.Value.IsValid() ||
                !MeshEntry.Value->TryGetString(AssetName) ||
                AssetName.IsEmpty())
            {
                OutError = FString::Printf(TEXT("Botanical family mesh mapping is invalid for %s."), *MeshEntry.Key);
                return false;
            }
            OutFamilyMeshAssetNames.Add(MeshEntry.Key, AssetName);
        }

        return true;
    }
}

void USeedSporeDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    FString Error;
    if (!LoadBundledData(Error))
    {
        UE_LOG(LogTemp, Error, TEXT("Seed/spore reference data failed to load: %s"), *Error);
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("Loaded seed/spore reference data: %d towers, %d waves, %d recipes, %d routes."),
        GetTowerCount(), GetWaveCount(), GetRecipeCount(), GetRouteCount());
}

bool USeedSporeDataSubsystem::LoadBundledData(FString& OutError)
{
    const FString FilePath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Gem TD v7.9 data.json"));
    return LoadFromFile(FilePath, OutError);
}

bool USeedSporeDataSubsystem::LoadFromFile(const FString& FilePath, FString& OutError)
{
    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *FilePath))
    {
        OutError = FString::Printf(TEXT("Could not read reference data file: %s"), *FilePath);
        return false;
    }

    TSharedPtr<FJsonObject> ParsedRoot;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, ParsedRoot) || !ParsedRoot.IsValid())
    {
        OutError = FString::Printf(TEXT("Reference data is not valid JSON: %s"), *FilePath);
        return false;
    }

    const TSharedPtr<FJsonObject>* TowerObject = nullptr;
    if (!ParsedRoot->TryGetObjectField(TEXT("towers"), TowerObject) || TowerObject == nullptr || !TowerObject->IsValid())
    {
        OutError = TEXT("Reference data is missing the towers object.");
        return false;
    }

    TMap<FString, TSharedPtr<FJsonObject>> ParsedTowers;
    for (const TPair<FString, TSharedPtr<FJsonValue>> Entry : (*TowerObject)->Values)
    {
        const TSharedPtr<FJsonObject>* TowerRecord = nullptr;
        if (Entry.Value.IsValid() && Entry.Value->TryGetObject(TowerRecord) && TowerRecord != nullptr && TowerRecord->IsValid())
        {
            ParsedTowers.Add(Entry.Key, *TowerRecord);
        }
    }

    const FString DisplayDataPath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("Data"), TEXT("Botanical Display Names.json"));
    FString DisplayDataText;
    if (!FFileHelper::LoadFileToString(DisplayDataText, *DisplayDataPath))
    {
        OutError = FString::Printf(TEXT("Could not read botanical display data file: %s"), *DisplayDataPath);
        return false;
    }

    TSharedPtr<FJsonObject> ParsedDisplayData;
    const TSharedRef<TJsonReader<>> DisplayDataReader = TJsonReaderFactory<>::Create(DisplayDataText);
    if (!FJsonSerializer::Deserialize(DisplayDataReader, ParsedDisplayData) || !ParsedDisplayData.IsValid())
    {
        OutError = FString::Printf(TEXT("Botanical display data is not valid JSON: %s"), *DisplayDataPath);
        return false;
    }

    TMap<FString, FString> ParsedDisplayNames;
    TMap<FString, FString> ParsedScientificNames;
    TMap<FString, FString> ParsedMeshAssetNames;
    TMap<FString, FString> ParsedFamilyMeshAssetNames;
    FString ParsedDefaultMeshAssetName;
    FString DisplayDataError;
    if (!BuildBotanicalDisplayNames(
        ParsedTowers,
        *ParsedDisplayData,
        ParsedDisplayNames,
        ParsedScientificNames,
        ParsedMeshAssetNames,
        ParsedFamilyMeshAssetNames,
        ParsedDefaultMeshAssetName,
        DisplayDataError))
    {
        OutError = DisplayDataError;
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* WaveArray = nullptr;
    const TArray<TSharedPtr<FJsonValue>>* RecipeArray = nullptr;
    const TArray<TSharedPtr<FJsonValue>>* RouteArray = nullptr;
    const TSharedPtr<FJsonObject>* MergeObject = nullptr;
    if (!ParsedRoot->TryGetArrayField(TEXT("waves"), WaveArray) || WaveArray == nullptr ||
        !ParsedRoot->TryGetArrayField(TEXT("recipes"), RecipeArray) || RecipeArray == nullptr ||
        !ParsedRoot->TryGetArrayField(TEXT("routes"), RouteArray) || RouteArray == nullptr ||
        !ParsedRoot->TryGetObjectField(TEXT("equal_gem_merges"), MergeObject) || MergeObject == nullptr || !MergeObject->IsValid())
    {
        OutError = TEXT("Reference data is missing waves, recipes, routes, or equal-gem merge rules.");
        return false;
    }

    TMap<FString, FString> ParsedPairMerges;
    TMap<FString, FString> ParsedFourMerges;
    if (!ReadObjectMap(*MergeObject, TEXT("pair"), ParsedPairMerges) ||
        !ReadObjectMap(*MergeObject, TEXT("four"), ParsedFourMerges))
    {
        OutError = TEXT("Reference data is missing pair or four-tower merge rules.");
        return false;
    }

    Root = MoveTemp(ParsedRoot);
    Towers = MoveTemp(ParsedTowers);
    TowerDisplayNames = MoveTemp(ParsedDisplayNames);
    TowerScientificNames = MoveTemp(ParsedScientificNames);
    TowerMeshAssetNames = MoveTemp(ParsedMeshAssetNames);
    FamilyMeshAssetNames = MoveTemp(ParsedFamilyMeshAssetNames);
    DefaultTowerMeshAssetName = MoveTemp(ParsedDefaultMeshAssetName);
    PairMerges = MoveTemp(ParsedPairMerges);
    FourMerges = MoveTemp(ParsedFourMerges);
    Waves = *WaveArray;
    Recipes = *RecipeArray;
    // Keep the source map untouched. Every basic spore has one fixed partner.
    for(const auto& Value : Recipes)
    {
        const auto RecipeObject=Value->AsObject();
        if(!RecipeObject || RecipeObject->GetStringField(TEXT("category"))!=TEXT("Basic slate")) continue;
        const TArray<TSharedPtr<FJsonValue>>* Partners=nullptr;
        if(RecipeObject->TryGetArrayField(TEXT("plus_one_of"),Partners) && Partners->Num()>1)
        {
            const TArray<TSharedPtr<FJsonValue>> FixedPair={(*Partners)[0]};
            RecipeObject->SetArrayField(TEXT("plus_one_of"),FixedPair);
        }
    }
    Routes = *RouteArray;
    OutError.Reset();
    return true;
}

bool USeedSporeDataSubsystem::IsSporeRecord(const FJsonObject& Record)
{
    // All twelve slate recipes share this marker. The King upgrade
    // uses the same base unit in the source data but lacks the marker.
    TArray<FString> Abilities;
    return Record.TryGetStringArrayField(TEXT("abilities"),Abilities) && Abilities.Contains(TEXT("A02J"));
}

const FJsonObject* USeedSporeDataSubsystem::FindTowerRecord(const FString& TowerId) const
{
    const TSharedPtr<FJsonObject>* Record = Towers.Find(TowerId);
    return Record != nullptr && Record->IsValid() ? Record->Get() : nullptr;
}

const FJsonObject* USeedSporeDataSubsystem::FindAbilityOverride(const FString& AbilityId) const
{
    const TSharedPtr<FJsonObject>* Overrides = nullptr;
    const TSharedPtr<FJsonObject>* Abilities = nullptr;
    const TSharedPtr<FJsonObject>* Ability = nullptr;
    if (Root.IsValid() && Root->TryGetObjectField(TEXT("raw_object_overrides"), Overrides) &&
        Overrides && Overrides->IsValid() && (*Overrides)->TryGetObjectField(TEXT("abilities"), Abilities) &&
        Abilities && Abilities->IsValid() && (*Abilities)->TryGetObjectField(AbilityId, Ability) &&
        Ability && Ability->IsValid())
    {
        return Ability->Get();
    }
    return nullptr;
}

const FJsonObject* USeedSporeDataSubsystem::FindTowerRawOverride(const FString& TowerId) const
{
    const TSharedPtr<FJsonObject>* Overrides = nullptr;
    const TSharedPtr<FJsonObject>* Units = nullptr;
    const TSharedPtr<FJsonObject>* Unit = nullptr;
    if (!Root.IsValid() ||
        !Root->TryGetObjectField(TEXT("raw_object_overrides"), Overrides) ||
        Overrides == nullptr || !Overrides->IsValid() ||
        !(*Overrides)->TryGetObjectField(TEXT("units"), Units) ||
        Units == nullptr || !Units->IsValid() ||
        !(*Units)->TryGetObjectField(TowerId, Unit) ||
        Unit == nullptr || !Unit->IsValid())
    {
        return nullptr;
    }

    return Unit->Get();
}

int32 USeedSporeDataSubsystem::GetQualityLevelCount() const
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Root.IsValid() && Root->TryGetArrayField(TEXT("quality"), Values) && Values != nullptr ? Values->Num() : 0;
}

int32 USeedSporeDataSubsystem::GetExtraChanceLevelCount() const
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Root.IsValid() && Root->TryGetArrayField(TEXT("extra_chance"), Values) && Values != nullptr ? Values->Num() : 0;
}

int32 USeedSporeDataSubsystem::GetUpgradeLinkCount() const
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Root.IsValid() && Root->TryGetArrayField(TEXT("upgrade_links"), Values) && Values != nullptr ? Values->Num() : 0;
}

int32 USeedSporeDataSubsystem::GetTestCount() const
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Root.IsValid() && Root->TryGetArrayField(TEXT("tests"), Values) && Values != nullptr ? Values->Num() : 0;
}

const FJsonObject* USeedSporeDataSubsystem::GetQualityLevelRecord(int32 Index) const
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Root.IsValid() && Root->TryGetArrayField(TEXT("quality"), Values) && Values != nullptr
        ? GetObjectAt(*Values, Index)
        : nullptr;
}

const FJsonObject* USeedSporeDataSubsystem::GetExtraChanceRecord(int32 Index) const
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Root.IsValid() && Root->TryGetArrayField(TEXT("extra_chance"), Values) && Values != nullptr
        ? GetObjectAt(*Values, Index)
        : nullptr;
}

const FJsonObject* USeedSporeDataSubsystem::GetUpgradeLinkRecord(int32 Index) const
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Root.IsValid() && Root->TryGetArrayField(TEXT("upgrade_links"), Values) && Values != nullptr
        ? GetObjectAt(*Values, Index)
        : nullptr;
}

const FJsonObject* USeedSporeDataSubsystem::GetTestRecord(int32 Index) const
{
    const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
    return Root.IsValid() && Root->TryGetArrayField(TEXT("tests"), Values) && Values != nullptr
        ? GetObjectAt(*Values, Index)
        : nullptr;
}

bool USeedSporeDataSubsystem::TryGetTowerDisplayName(const FString& TowerId, FString& OutDisplayName) const
{
    const FString* DisplayName = TowerDisplayNames.Find(TowerId);
    if (DisplayName == nullptr)
    {
        return false;
    }

    OutDisplayName = *DisplayName;
    return true;
}

bool USeedSporeDataSubsystem::TryGetTowerScientificName(const FString& TowerId, FString& OutScientificName) const
{
    const FString* ScientificName = TowerScientificNames.Find(TowerId);
    if (ScientificName == nullptr)
    {
        return false;
    }

    OutScientificName = *ScientificName;
    return true;
}

bool USeedSporeDataSubsystem::TryGetTowerMeshAssetName(const FString& TowerId, FString& OutAssetName) const
{
    const FString* AssetName = TowerMeshAssetNames.Find(TowerId);
    if (AssetName != nullptr)
    {
        OutAssetName = *AssetName;
        return true;
    }

    const TSharedPtr<FJsonObject>* TowerRecord = Towers.Find(TowerId);
    if (TowerRecord == nullptr || !TowerRecord->IsValid())
    {
        return false;
    }

    FString FamilyName;
    (*TowerRecord)->TryGetStringField(TEXT("family"), FamilyName);
    const FString* FamilyAssetName = FamilyMeshAssetNames.Find(FamilyName);
    OutAssetName = FamilyAssetName != nullptr ? *FamilyAssetName : DefaultTowerMeshAssetName;
    return !OutAssetName.IsEmpty();
}

bool USeedSporeDataSubsystem::TryGetTowerGoldCost(const FString& TowerId, int32& OutGoldCost) const
{
    if (!Towers.Contains(TowerId))
    {
        return false;
    }

    OutGoldCost = 0;
    const TSharedPtr<FJsonObject>* Overrides = nullptr;
    const TSharedPtr<FJsonObject>* Units = nullptr;
    const TSharedPtr<FJsonObject>* Unit = nullptr;
    double GoldCost = 0.0;
    if (Root.IsValid() &&
        Root->TryGetObjectField(TEXT("raw_object_overrides"), Overrides) &&
        Overrides != nullptr && Overrides->IsValid() &&
        (*Overrides)->TryGetObjectField(TEXT("units"), Units) &&
        Units != nullptr && Units->IsValid() &&
        (*Units)->TryGetObjectField(TowerId, Unit) &&
        Unit != nullptr && Unit->IsValid() &&
        (*Unit)->TryGetNumberField(TEXT("ugol"), GoldCost))
    {
        OutGoldCost = FMath::Max(0, FMath::FloorToInt(GoldCost));
    }
    return true;
}

bool USeedSporeDataSubsystem::TryGetDamageMultiplier(
    const FString& AttackType,
    const FString& ArmorType,
    float& OutMultiplier) const
{
    const TSharedPtr<FJsonObject>* Multipliers = nullptr;
    const TSharedPtr<FJsonObject>* AttackMultipliers = nullptr;
    double Multiplier = 1.0;
    if (!Root.IsValid() ||
        !Root->TryGetObjectField(TEXT("damage_multipliers"), Multipliers) ||
        Multipliers == nullptr || !Multipliers->IsValid() ||
        !(*Multipliers)->TryGetObjectField(AttackType, AttackMultipliers) ||
        AttackMultipliers == nullptr || !AttackMultipliers->IsValid() ||
        !(*AttackMultipliers)->TryGetNumberField(ArmorType, Multiplier))
    {
        return false;
    }
    OutMultiplier = static_cast<float>(Multiplier);
    return true;
}

bool USeedSporeDataSubsystem::TryGetDifficultyArmorBonus(
    const FString& Difficulty,
    const FString& ModeName,
    int32 WaveNumber,
    float& OutArmorBonus) const
{
    const TSharedPtr<FJsonObject>* Auras = nullptr;
    const TSharedPtr<FJsonObject>* Aura = nullptr;
    double ArmorBonus = 0.0;
    if (!Root.IsValid() ||
        !Root->TryGetObjectField(TEXT("difficulty_armor_auras"), Auras) ||
        Auras == nullptr || !Auras->IsValid() ||
        !(*Auras)->TryGetObjectField(Difficulty, Aura) ||
        Aura == nullptr || !Aura->IsValid() ||
        !(*Aura)->TryGetNumberField(TEXT("armor"), ArmorBonus))
    {
        return false;
    }

    OutArmorBonus = static_cast<float>(ArmorBonus);
    if (ModeName == TEXT("Classic") && WaveNumber >= 25 &&
        (Difficulty == TEXT("Hard") || Difficulty == TEXT("Extreme")))
    {
        const TSharedPtr<FJsonObject>* ClassicBonus = nullptr;
        double ExtraArmor = 0.0;
        if ((*Auras)->TryGetObjectField(TEXT("Classic hard or extreme at wave 25"), ClassicBonus) &&
            ClassicBonus != nullptr && ClassicBonus->IsValid() &&
            (*ClassicBonus)->TryGetNumberField(TEXT("armor"), ExtraArmor))
        {
            OutArmorBonus += static_cast<float>(ExtraArmor);
        }
    }
    return true;
}

bool USeedSporeDataSubsystem::TryGetExtraChanceUpgradeCost(int32& OutGoldCost) const
{
    const TSharedPtr<FJsonObject>* Overrides = nullptr;
    const TSharedPtr<FJsonObject>* Research = nullptr;
    const TSharedPtr<FJsonObject>* ExtraChanceUpgrade = nullptr;
    double GoldCost = 0.0;
    if (!Root.IsValid() ||
        !Root->TryGetObjectField(TEXT("raw_object_overrides"), Overrides) ||
        Overrides == nullptr || !Overrides->IsValid() ||
        !(*Overrides)->TryGetObjectField(TEXT("research"), Research) ||
        Research == nullptr || !Research->IsValid() ||
        !(*Research)->TryGetObjectField(TEXT("R001"), ExtraChanceUpgrade) ||
        ExtraChanceUpgrade == nullptr || !ExtraChanceUpgrade->IsValid() ||
        !(*ExtraChanceUpgrade)->TryGetNumberField(TEXT("gglb"), GoldCost))
    {
        return false;
    }
    OutGoldCost = FMath::Max(0, FMath::FloorToInt(GoldCost));
    return true;
}

const FJsonObject* USeedSporeDataSubsystem::GetWaveRecord(int32 Index) const
{
    return GetObjectAt(Waves, Index);
}

const FJsonObject* USeedSporeDataSubsystem::GetRecipeRecord(int32 Index) const
{
    return GetObjectAt(Recipes, Index);
}

const FJsonObject* USeedSporeDataSubsystem::GetRouteRecord(int32 Index) const
{
    return GetObjectAt(Routes, Index);
}

int32 USeedSporeDataSubsystem::GetClassicFinalWave() const
{
    return GetFinalWaveForMode(TEXT("Classic"));
}

int32 USeedSporeDataSubsystem::GetFinalWaveForMode(const FString& ModeName) const
{
    const TSharedPtr<FJsonObject>* ModesObject = nullptr;
    const TSharedPtr<FJsonObject>* Mode = nullptr;
    double FinalWave = 0.0;
    if (!Root.IsValid() ||
        !Root->TryGetObjectField(TEXT("modes"), ModesObject) ||
        ModesObject == nullptr || !ModesObject->IsValid() ||
        !(*ModesObject)->TryGetObjectField(ModeName, Mode) ||
        Mode == nullptr || !Mode->IsValid() ||
        !(*Mode)->TryGetNumberField(TEXT("final_wave"), FinalWave))
    {
        return 0;
    }

    return FMath::Max(0, FMath::FloorToInt(FinalWave));
}

bool USeedSporeDataSubsystem::TryResolveEqualMerge(const FString& SourceTowerId, int32 TowerCount, FString& OutTargetId) const
{
    const TMap<FString, FString>* MergeTable = nullptr;
    if (TowerCount == 2)
    {
        MergeTable = &PairMerges;
    }
    else if (TowerCount == 4)
    {
        MergeTable = &FourMerges;
    }
    else
    {
        return false;
    }

    const FString* TargetId = MergeTable->Find(SourceTowerId);
    if (TargetId == nullptr)
    {
        return false;
    }

    OutTargetId = *TargetId;
    return true;
}
