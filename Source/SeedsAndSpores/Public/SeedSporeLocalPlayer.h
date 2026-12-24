#pragma once
#include "CoreMinimal.h"
#include "Engine/LocalPlayer.h"
#include "SeedSporeLocalPlayer.generated.h"

UCLASS()
class SEEDSANDSPORES_API USeedSporeLocalPlayer : public ULocalPlayer
{
    GENERATED_BODY()
public:
    virtual bool GetProjectionData(FViewport* Viewport, FSceneViewProjectionData& ProjectionData,
        int32 StereoViewIndex=INDEX_NONE) const override;
};
