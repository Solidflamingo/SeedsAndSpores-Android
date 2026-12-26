#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SeedSporeRunBook.h"
#include "SeedSporeDefenseController.generated.h"

class AStaticMeshActor;
class ASeedSporeTower;
class ASeedSporeDefensePawn;

UCLASS()
class SEEDSANDSPORES_API ASeedSporeDefenseController : public APlayerController
{
    GENERATED_BODY()

public:
    struct FPetalBurst { FVector Position; double At; };
    TArray<FPetalBurst> Petals;
    struct FGoldFloat { FVector Position; double At; int32 Gold; };
    TArray<FGoldFloat, TInlineAllocator<24>> GoldFloats;
    void FrameWaveStart();
    void FramePlanting(const FVector* Plot=nullptr);
    void OnBugPop(FVector P, int32 Gold)
    {
        if(Gold>0)
        {
            if(GoldFloats.Num()>=24)GoldFloats.RemoveAt(0);
            GoldFloats.Add(FGoldFloat{P,FPlatformTime::Seconds(),Gold});
        }
        if(ReducedMotion)return;
        if(Petals.Num()>=12)Petals.RemoveAtSwap(0);
        Petals.Add(FPetalBurst{P,FPlatformTime::Seconds()});
    }
    double SeedRewardAt=-100;
    FVector SeedRewardSite=FVector::ZeroVector;
    int32 SeedRewardRank=0;
    bool SeedFused=false;
    double RewardAt=-10;
    FVector RewardSite=FVector::ZeroVector;
    FString RewardId, RewardName;
    bool FiveSeedBloom=false;
    bool SpecialBloom=false;
    TArray<FVector> BloomSources;
    void CelebrateTower(ASeedSporeTower* Tower,bool Special,const TArray<ASeedSporeTower*>& Ingredients);
    double WaveAt=-10;
    FString WaveCaption;
    enum class EScene : uint8 { None, Arrival, Defeat, Results, Inspect, Retry };
    EScene Scene=EScene::None;
    float SceneAge=0, SceneWidth=0;
    FVector SceneFrom=FVector::ZeroVector,KeeperStart=FVector::ZeroVector;
    void Stage(EScene Next);
    void AnimateScene(float Dt);
    bool Fusing() const {return !FusionSeeds.IsEmpty();}
    bool UsesReducedMotion() const { return ReducedMotion; }
    void WaveNotice(FString Caption){WaveAt=FPlatformTime::Seconds();WaveCaption=MoveTemp(Caption);}
    int32 CleanWaves=0;
    bool WaveLeaked=false;
    void OnGardenLeak(){LeakAt=FPlatformTime::Seconds();WaveLeaked=true;}
    ASeedSporeDefenseController();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
#if PLATFORM_ANDROID || PLATFORM_IOS || WITH_EDITOR
    void PaceMobile();
    FIntPoint PaceSize=FIntPoint::ZeroValue;
    double LastPaceTime=0;
    int32 ScenePercent=0, MaxScenePercent=100, MinScenePercent=50;
    int32 StableWindows=0;
    int32 SlowWindows=0;
    int32 WindowFrames=0, LateFrames=0;
    double WindowSeconds=0;
#endif
    virtual void SetupInputComponent() override;
    using APlayerController::InputKey;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    using APlayerController::InputTouch;
    virtual bool InputTouch(FTouchId Id,ETouchType::Type Type,const FVector2D& At,float Force,uint64 Stamp) override;
    bool MineOpen=false;
    bool SwapOpen=false;
    ASeedSporeTower* GetSelectedWorldTower() const { return SelectedWorldTower.Get(); }

    bool IsRemoving() const {return bRemove;}
    bool IsBuilding() const {return bBuilding;}
    const TArray<FVector>& GetOrders() const {return Orders;}
    bool HasPreview() const { return bHasPreview; }
    const FVector& GetPreviewLocation() const { return PreviewLocation; }
    const FString& GetPreviewProblem() const { return PreviewProblem; }
    int32 GetUpgradeBranch() const { return UpgradeBranch; }

private:
    enum class EFront : uint8 { Playing, Title, Solo, History, Multi, Options, Pause, Leave, Entering };
    EFront Front=EFront::Playing;
    UPROPERTY(Transient)
    TObjectPtr<USeedSporeRunBook> Book;
    UPROPERTY(Transient)
    TObjectPtr<class UTexture2D> MazePhoto;
    bool Recorded=false,NewBest=false,BookSaved=false,PhotoLarge=false;
    int32 RunPage=0,PlantPage=0;
    double TallyAt=0;
    void LoadBook();
    void ShowRun(int32 Index);
    void LogRun(class ASeedSporeDefenseGameMode* Game);
    bool TakePhoto(class ASeedSporeDefenseGameMode* Game,const FString& Slot);
    bool SettingsFromSolo=false, FromRun=false, ReducedMotion=false, ShowPathArrows=true;
    int32 MultiChoice=0;
    enum : int32 { WelcomeTour=-3, PlantTour=-2, DefenceTour=-1, SecondRollTour=0, MazeTour=1, GroveTour=2 };
    int32 TourPage=0;
    float TourFade=-1.f;
    FVector TourKeeper=FVector::ZeroVector;
    bool TourDug=false;
    void FrameFirstRoll(ASeedSporeDefenseGameMode* Mode,ASeedSporeDefensePawn* Keeper,float Dt);
    void AdvanceIntro();
    float TourWidth=2020.f;
    bool LessonManual=false;
    void FocusSeed();
    bool CallSeed(ASeedSporeTower* Plant,bool Merge=false);
    void UpdateSeedCamera(ASeedSporeDefensePawn* Camera,float Dt);
    TWeakObjectPtr<ASeedSporeTower> FocusSeedTarget;
    float FocusTime=-1.f, ReturnTime=-1.f;
    FVector CameraFrom=FVector::ZeroVector, CameraTo=FVector::ZeroVector;
    float FromWidth=0.f, ReturnWidth=0.f;
    float PlotDuration=0.f;
    void CancelCameraEase(){FocusTime=ReturnTime=-1.f;PlotDuration=0.f;}
    bool BeginFusion(class ASeedSporeDefenseGameMode* Game,int Count,int Upgrade=INDEX_NONE);
    void PlayFusion(class ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt);
    TArray<TWeakObjectPtr<ASeedSporeTower>> FusionSeeds;
    enum class EMergeShow : uint8 { Bud, Bloom, OneShot, Ancient };
    EMergeShow MergeShow=EMergeShow::Bud;
    int FusionRecipe=INDEX_NONE, FusionStrength=0;
    TArray<TPair<double,FVector>> BladeHistory;
    int WaterBranch=INDEX_NONE, FusionPower=0, FusionStyle=0;
    FVector LastKickSpot=FVector::ZeroVector;
    FVector KeeperHome=FVector::ZeroVector;
    UPROPERTY(Transient)
    TArray<TObjectPtr<class UInstancedStaticMeshComponent>> FusionMeshes;
    void PrepareFusionMeshes(ASeedSporeDefensePawn* KeeperPawn);
    float FusionTime=0.f,RevealTime=-1.f,ImpactHold=0.f;
    // RevealTime runs faster for seed pairs. Give both kinds of combine half a real second.
    float RevealRate() const;
    float NameHold() const {return WaterBranch==INDEX_NONE?.5f*RevealRate():0.f;}
    FVector FusionOrigin=FVector::ZeroVector;
    bool LessonBloom() const {return Fusing() && RevealTime>=0.f;}
    int32 SchoolPick=-1, SchoolExplained=-1;
    bool SchoolRecapDone=false;
    float MenuReturnFade=-1.f;
    UPROPERTY(Transient) TObjectPtr<class UTextureRenderTarget2D> LessonView;
    UPROPERTY(Transient) TObjectPtr<class USceneCaptureComponent2D> LessonCamera;
    UPROPERTY(Transient) TArray<TObjectPtr<class UStaticMeshComponent>> LessonModels;
    float LessonAge=0.f,LessonFrame=-1.f;
    void ShowPoppies(class ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt);
    void OpenLessonPreview(ASeedSporeDefensePawn* Camera,const FVector& Site);
    void ShowSpores(class ASeedSporeDefenseGameMode* Game,ASeedSporeDefensePawn* Camera,float Dt);
    void CloseLessonPreview();
    int SchoolSporePage=0;
    bool SchoolMovedSpore=false;
    bool FusionSpore=false, FusionNetwork=false;
    FString LessonFormula;
    UPROPERTY(Transient) TObjectPtr<class ASeedSporeTower> LessonTrap;
    UPROPERTY(Transient) TObjectPtr<class ASeedSporeCreep> LessonBug;
    float LessonHit=-1.f, LessonBugX=0.f;
    static constexpr int32 StatPages=7;
    static constexpr float CameraHintSeconds=4.f;
    int32 SchoolStatPage=0, PreviewedRound=-1;
    float SchoolCardAge=0.f, SchoolRangeMix=0.f, RouteAge=0.f;
    bool SchoolClosing=false, SchoolCardDone=false, SchoolMoveSeen=false, SchoolUpgradeSeen=false, SchoolSporeRuleSeen=false;
    double RouteCursor() const;
    bool SawCavern=false, InviteTutorial=false, InviteRecorded=false;
    bool SchoolOddsSeen=false;
    float CameraHintAge=-1.f, CameraHintFade=-1.f;
    void ManualCameraMoved();
    int SchoolRouteSeen=-1, ReturnRouteRound=-1;
    bool PinLessonDone=false, FeeLessonDone=false;
    float RangeTime=0.f;
    FVector RestSite=FVector::ZeroVector;
    int32 RingPage=0;
    double SporeDiscoveryAt=0.;
    bool DiscoveryHeard=false;
    bool SchoolGarden=false, SchoolShop=false, SchoolGuide=false, SchoolSpeed=false;
    struct FLesson
    {
        int32 Key;
        FString Title, Tip;
        FVector Point=FVector::ZeroVector;
    };
    FLesson NextLesson(class ASeedSporeDefenseGameMode* Rules) const;
    bool HandleLesson(class ASeedSporeDefenseGameMode* Rules,int32 Key);
    void FrameLesson(class ASeedSporeDefenseGameMode* Rules,ASeedSporeDefensePawn* Camera,float Dt);
    float TourTime=-1.f, FinaleTime=-1.f;
    bool WatchingManually=false;
    void FrameExhibition(ASeedSporeDefenseGameMode* Mode,ASeedSporeDefensePawn* Camera,float Time,bool Welcome);
    FVector TourReturn=FVector::ZeroVector;
    double PlantPromptAt=-10, LeakAt=-10, ClickAt=-10;
    FVector2D MenuPoint=FVector2D::ZeroVector;
    double MenuEpoch=0, MenuChanged=0;
    void MenuBack();
    void FrontCommand(int32 Key);
    bool bTouchMode=false;
    bool bAppleLayout=PLATFORM_IOS;
    FVector PlantStand=FVector::ZeroVector;
    float PlantTime=0;
    double SproutAt=-10;
    double TapAt=-10;
    FVector TapWorld=FVector::ZeroVector;
    double FlourishAt=-10;
    FVector FlourishWorld=FVector::ZeroVector;
    FVector SproutSite=FVector::ZeroVector;
    bool ShopOpen=false,BoostPanel=false;
    bool ShopSuccess=false;
    FString ShopNote;
    double ShopNoteUntil=0, OddsChangedAt=-100., SignTappedAt=-100.;
    FVector BadSite=FVector::ZeroVector;
    FString SiteError;
    double SiteErrorUntil=0;
    int32 FlashCommand=0;
    double FlashUntil=0;
    TWeakObjectPtr<AStaticMeshActor> RockOrder;
    float TrimTime=0;
    void OrderRock(FVector Site);
    TArray<FVector> MergeOrigins;
    int32 RecipePage=0;
    void MarkSite(FVector Site);
    void ResetPlan();
    TWeakObjectPtr<ASeedSporeTower> TouchDetails;
    TArray<FString> IngredientLabels;
    TWeakObjectPtr<ASeedSporeTower> HintTower;
    FString TouchHint;
    double TouchHintUntil=0;
    double TwistSlack=0.;
    bool bContact[2]={false,false};
    FVector2D Fingers[2]={FVector2D::ZeroVector,FVector2D::ZeroVector};
    FVector2D TouchStart=FVector2D::ZeroVector;
    bool bGesture=false;
    int32 TouchCommand=0;
    void TouchStartAt(ETouchIndex::Type Finger,FVector Position);
    void TouchSlide(ETouchIndex::Type Finger,FVector Position);
    void TouchEndAt(ETouchIndex::Type Finger,FVector Position);
    void TouchCancel();
    bool PointerAt(FVector2D& Position) const;
    bool ScreenGround(FVector2D Screen,FVector& Point) const;
    bool GetCursorGround(FVector& Point) const;
    void ZoomIn();
    void ZoomOut();
    void CenterLane();
    void CenterOnKeeper();
    void RestartRun();
    void BuildHere();
    void PreviewUpgrade(int32 Choice);
    void ApplyUpgrade(int32 Choice);

    void SelectFirstTowerSlot();
    void SelectSecondTowerSlot();
    void CycleTowerSelection();
    void SelectTowerSlot(int32 Slot);
    void PlaceSelectedTower();
    void SelectTowerUnderCursor();
    void RollTower();
    void ThirdPlant(){SelectTowerSlot(2);}
    void FourthPlant(){SelectTowerSlot(3);}
    void FifthPlant(){SelectTowerSlot(4);}
    void UpgradeQuality();
    void UpgradeExtraChance();
    void MergePair();
    void MergeFour();
    void UpgradeSelectedTower();
    void UpgradeSelectedTowerSecondPath();
    void CraftSelectedRecipe();
    void CycleRecipeForward();
    void CycleRecipeBackward();
    void CycleMode();
    void CycleDifficulty();
    void CycleRoute();
    void StartNextWave();

    UPROPERTY(Transient)
    TObjectPtr<AStaticMeshActor> PlacementMarker;

    TWeakObjectPtr<ASeedSporeTower> SelectedWorldTower;
    TWeakObjectPtr<AStaticMeshActor> SelectedRock;
    bool bTargeting=false, bRelocating=false;
    TWeakObjectPtr<class ASeedSporeCreep> SelectedEnemy;
    ASeedSporeCreep* EnemyAt(FVector2D Mouse) const;
    bool InventoryOpen=false;
    int32 InventoryPage=0, GoalPage=0;
    bool GardenInspect=false;
    TArray<TWeakObjectPtr<ASeedSporeTower>> RecipeSites;
    int32 SiteRecipe=INDEX_NONE;
    static constexpr int MaxPins=3;
    TArray<int32> PinnedRecipes, PinsAtOpen;
    int32 PreviewRecipe=INDEX_NONE;
    int32 FirstPin() const {return PinnedRecipes.IsEmpty()?INDEX_NONE:PinnedRecipes[0];}
    void ResetPins(){PinnedRecipes.Reset();PinsAtOpen.Reset();PreviewRecipe=INDEX_NONE;}

    FBox2D RecipeWindow=FBox2D(ForceInit);
    bool RecipeMouse=false;
    float RecipeOffset=0,RecipeLimit=0,RecipeScale=1,DragOrigin=0;
    static constexpr float PlantDuration=.9f/(1.35f*1.15f*1.11f);
    TArray<TWeakObjectPtr<ASeedSporeTower>> InventorySlots;
    void ToggleInventory();
    int32 ViewedRecipe=INDEX_NONE;
    int32 PendingRecipe=INDEX_NONE;
    FString PendingUpgrade, UpgradeSource;
    TWeakObjectPtr<ASeedSporeTower> PendingPlant;
    TWeakObjectPtr<ASeedSporeTower> LowerSeed;
    double LowerUntil=0;
    void RequestCombine();
    bool OrderAttack();
    bool PickOccupiedTile(FVector Tile);
    void PickDefense(FVector2D Mouse);
    FString Feedback;
    double FeedbackUntil=0;
    TWeakObjectPtr<ASeedSporeDefensePawn> FocusedPawn;
    int32 FocusedRoute = INDEX_NONE;
    int32 UpgradeBranch = 0;
    void ClickCommand(int32 Key,FVector2D Mouse);
    void CancelOrders();
    TArray<FVector> Orders;
    FVector2D CheckAnchor=FVector2D::ZeroVector;
    int32 CaptureStage=0;
    float CaptureTime=0;
    friend class ASeedSporeDefenseHUD;
    void CheckGarden(float DeltaSeconds);
    bool bBuilding=false;
    bool bSteer=false;
    bool bRemove=false;
    bool bHasPreview = false;
    FVector PreviewLocation = FVector::ZeroVector;
    FString PreviewProblem;

};
