#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "SeedSporeDefensePawn.generated.h"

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
    void MoveKeeper(float DeltaSeconds);
    void PanCamera(FVector Direction, float DeltaSeconds);
    void MoveTo(const FVector& Destination);
    FVector ShakeOffset=FVector::ZeroVector;
    void LookAtPoint(FVector P);
    FVector GetFocus() const {return Focus;}
    float GetViewWidth() const;
    void StopPlanting(){bWalking=false;Dig=0;}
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
    double TravelYaw=68.;
    float WalkBlend=0;
    FVector Focus=FVector::ZeroVector;
    float Gait=0.f;
    float Dig=0.f;
    FVector Goal = FVector::ZeroVector;
    bool bWalking = false;
};
