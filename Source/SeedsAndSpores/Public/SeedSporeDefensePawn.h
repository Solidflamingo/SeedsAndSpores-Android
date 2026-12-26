#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Camera/CameraActor.h"
#include "SeedSporeDefensePawn.generated.h"

UCLASS()
class ASeedSporeGardenCamera : public ACameraActor
{
    GENERATED_BODY()
public:
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& OutResult) override;
};

class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class SEEDSANDSPORES_API ASeedSporeDefensePawn : public APawn
{
    GENERATED_BODY()

public:
    ASeedSporeDefensePawn();
    void UseMapCamera(APlayerController* PC);
    TWeakObjectPtr<class ACameraActor> MapCamera;
    void FocusRoute(const TArray<FVector>& Route);
    void Kneel(float Drop,float Bend);
    void MoveKeeper(float DeltaSeconds);
    void VisitLeap(float Phase,bool Landing);
    // Distance from one foot strike to the next in unscaled model cm.
    static constexpr double RunStep=138.;
    void RunPose(double PhaseRadians,double Weight);
    void BootSeed(FVector Feet,FVector Target,float Heading,double Time);
    void SlamSeed(FVector Site,double Age);
    FVector SpadeEdge() const;
    void ScoopSeed(FVector Feet,float Stride,float Wind,float DigIn,float Throw,float Face,float Jump=0,float Cast=0);
    void PanCamera(FVector Direction, float DeltaSeconds);
    void MoveTo(const FVector& Destination);
    FVector ShakeOffset=FVector::ZeroVector;
    void LookAtPoint(FVector P);
    FVector GetFocus() const {return Focus;}
    float GetViewWidth() const;
    double OrbitYaw=0.;
    void TwistZoom(FVector2D From,FVector2D To,FVector2D Size,double Twist,double Scale);
    void StopPlanting(){bWalking=false;Dig=PourLeft=0;FreeRun=false;}
    void StartPour(FVector Site){WaterSite=Site;PourLeft=.9f;RestClock=0;bWalking=false;}
    void TrimHedge(float Age);
    void SetTools(bool Can,bool Shovel,float Tilt=0);
    void WaterColony(FVector Site,float Phase,float Tilt)
    {
        WaterSite=Site;
        PourLeft=.9f*FMath::Clamp(1.f-Phase,0.f,1.f);
        SetTools(true,false,Tilt);
    }
    void RunTo(FVector Site);
    FVector RunMarker=FVector::ZeroVector;
    double RunMarkerAt=-10.;
    void FacePlant(const FVector& Site);
    void PlantSeed() {Dig=0.4f;}
    void Zoom(float Factor);

private:
    UPROPERTY(VisibleAnywhere)
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UCameraComponent> CameraComponent;

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> Keeper;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Limbs;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> LooseTool;
    UPROPERTY()
    TObjectPtr<UStaticMesh> HeldTool;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> Expressions;
    void Emote(int Mood);
    double LastEmote=-1.;
    int CurrentMood=0;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Grip;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> WaterCan;
    UPROPERTY()
    TObjectPtr<class UInstancedStaticMeshComponent> Drops;
    void Articulate(double LeftBend,double RightBend,FRotator Tool,double LeftKnee=0,double RightKnee=0);
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> Snips;
    float PourLeft=0;
    FVector WaterSite=FVector::ZeroVector;
    bool FreeRun=false;
    void DetailPose(FRotator Head,FRotator Hair,FRotator Handle);
    float RestClock=0;
    double TravelYaw=68.;
    float WalkBlend=0;
    FVector Focus=FVector::ZeroVector;
    double LastFootAt=-1.;
    int LastFoot=INDEX_NONE;
    float Gait=0.f;
    float Dig=0.f;
    FVector Goal = FVector::ZeroVector;
    bool bWalking = false;
};
