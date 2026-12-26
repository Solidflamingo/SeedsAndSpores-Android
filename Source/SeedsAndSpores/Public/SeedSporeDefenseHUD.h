#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "GameFramework/HUD.h"
#include "SeedSporeDefenseHUD.generated.h"

UCLASS()
class SEEDSANDSPORES_API ASeedSporeDefenseHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
    bool LobbyKey(int Key);
    TSharedPtr<struct FGardenLocalRoom> LocalRoom;
    int Visiting=0;
    FVector VisitorGoal=FVector::ZeroVector;
#if WITH_EDITOR
    void CheckSchool(class ASeedSporeDefenseGameMode* M, class ASeedSporeDefenseController* PC, class ASeedSporeDefensePawn* Gardener);
#endif
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    int32 CommandAt(FVector2D Point) const;
    bool MatchupOpen=false;
    int32 BuffOpen=0;
    struct FEffectInfo { int32 Group; FString Name,Plant,Id,Detail; };
    TArray<FEffectInfo> VisibleEffects, InspectedEffects;
    int32 EffectIndex=0;
    void InspectEffect(int32 Key);
    bool RaceRoster=false;
    bool GuideOpen=false, WaveBook=false, FromCavern=false;
    int32 GateWave=0,GateTier=0;
    bool GateTest=false;
    FString GatePortrait;
    int32 WavePage=0, WaveSelection=INDEX_NONE;
    void GuideCommand(int32 Id);
private:
    UPROPERTY(Transient)
    TObjectPtr<class UFont> Face;
    int32 BugTour=0, GuideTour=0;
    int32 Lesson=0, Section=0, Sheet=0, FocusEntry=0, GradeIndex=0;
    TArray<FString> Starts[6];
    TArray<FString> Catalog[4];
    TArray<int32> GuideLinks;
    int32 LinkPage=0;
    TArray<TPair<FBox2D,int32>> Buttons;
    UPROPERTY(Transient)
    TMap<FString,TObjectPtr<class UTexture2D>> Icons;
    TArray<TWeakObjectPtr<class ASeedSporeTower>> Ready;
    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> MenuFrame;
    UPROPERTY(Transient)
    TObjectPtr<class UStaticMesh> SowVine;
    UPROPERTY(Transient)
    TObjectPtr<class UStaticMesh> SowBud;
    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> Wordmark;
    UPROPERTY(Transient)
    TArray<TObjectPtr<class UTexture2D>> CornerMasks;
    double TrackAt=0;
    int64 DamageReadout=0,DamageBucket=0,DamageBurst=0;
    double DamagePulseAt=-1.,DamageBatchAt=-1.;
    bool HidMenuWorld=false, TriedMenu=false, PlayedBloom=false;
    UPROPERTY(Transient)
    TMap<FString,TObjectPtr<class UMaterialInstanceDynamic>> Embroidered;
    UPROPERTY(Transient)
    TObjectPtr<class ULineBatchComponent> GroundRings;
    double CheckTime=0;
    struct FRecipeInput
    {
        TWeakObjectPtr<class ASeedSporeTower> Plant;
        FString Type;
        bool Draft;
    };
    TArray<FRecipeInput> LastInputs;
    int32 InputRolls=INDEX_NONE;
    bool InputBuild=false;
    double LastReveal=-1;
    FString CompletedGoal;
    double GoalReadyAt=-10;
    double LuckyAt=-10;
    FString DrawType;
    TWeakObjectPtr<ASeedSporeTower> LastDrawSeed;
    TWeakObjectPtr<ASeedSporeTower> DrawSelection;
    int32 DrawPage=INDEX_NONE;
    TArray<TWeakObjectPtr<ASeedSporeTower>> LuckySeeds,SporeSeeds,BloomSeeds,PairSeeds;
    UPROPERTY(Transient)
    TArray<TObjectPtr<class UStaticMeshComponent>> RollMarkers;
    UPROPERTY(Transient)
    TArray<TObjectPtr<class UStaticMesh>> MarkerMeshes;
    UPROPERTY(Transient)
    TObjectPtr<class UMaterialInterface> RecipeHalo;
    UPROPERTY(Transient)
    TObjectPtr<class UStaticMesh> HaloPlane;
    TSet<FString> DrawProducts;
};
