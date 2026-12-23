#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace SeedSporeBoard
{
    // build_board.py uses source coordinates in cm, a 12 m margin and a 1.5 m rim.
    // The current FBXs include a second factor of 100. Fit bounds rather than
    // accumulating scale, so reimported assets in correct units also work.
    constexpr double PlayRadius = 10800.0;
    constexpr double SoilZ = 10.0;
    constexpr double SourceCell = 128.0;
    // Independent visual scales relative to the 1.10.9 board.
    constexpr double BaseScale = 1.323;
    constexpr double TileScale = BaseScale * 1.05;
    constexpr double SeedScale = BaseScale * 1.10;
    constexpr double RockWidth = SourceCell * BaseScale * .97 * 1.20;
    constexpr double Cell = SourceCell * TileScale;
    constexpr double TowerWidth = 115.0;
    constexpr double CreepWidth = 100.8;
    constexpr double BuilderWidth = 142.8;
    constexpr double PreviewWidth = 109.2;
    constexpr const TCHAR* MarkerPath = TEXT("/Game/Art/Gameplay/SM_Builder_Placement.SM_Builder_Placement");

    inline void Fit(UStaticMeshComponent* Component, double Width)
    {
        if (Component && Component->GetStaticMesh())
        {
            const FVector Extent = Component->GetStaticMesh()->GetBounds().BoxExtent;
            const double Span = 2.0 * FMath::Max(Extent.X, Extent.Y);
            if (Span > UE_SMALL_NUMBER)
            {
                Component->SetRelativeScale3D(FVector(Width / Span));
            }
        }
    }

    inline FVector Snap(const FVector& Position)
    {
        return FVector(FMath::GridSnap(Position.X, Cell), FMath::GridSnap(Position.Y, Cell), SoilZ);
    }
}
