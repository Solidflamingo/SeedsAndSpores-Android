#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace SeedSporeBoard
{
    // build_board.py uses source coordinates in cm, a 12 m margin and a 1.5 m rim.
    // The current FBXs include a second factor of 100. Fit bounds rather than
    // accumulating scale, so reimported assets in correct units also work.
    // Tile-relative pieces inherit ModelScale from Cell. Only fixed-size meshes need it explicitly.
    constexpr double ModelScale = 1.80;
    // Combat data and displayed ranges use the old board units. Keep reach in tiles unchanged.
    inline double CombatDistanceSquared(const FVector& A,const FVector& B)
    {
        return FVector::DistSquared2D(A,B)/(ModelScale*ModelScale);
    }
    constexpr double KeeperScale = 1.05;
    constexpr double KeeperSpeed = 845.64 * 1.75 * 1.50;
    constexpr double PlayRadius = 10800.0 * ModelScale;
    constexpr double SoilZ = 10.0;
    constexpr double SourceCell = 128.0;
    // Independent visual scales relative to the 1.10.9 board.
    constexpr double BaseScale = 1.323;
    constexpr double FootprintGrowth = 1.15 * 1.10 * 1.20 * ModelScale;
    constexpr float MinViewWidth = 525.f;
    constexpr float MaxViewWidth = 12600.f * ModelScale;
    constexpr double TileScale = BaseScale * 1.05 * FootprintGrowth;
    constexpr double Cell = SourceCell * TileScale;
    // Keep the projected canopy out of the next lane at the 60 degree camera pitch.
    constexpr double HedgeWidth = Cell;
    constexpr double SoilTop = Cell*7.8/128.;
    constexpr double CameraDownAngle = 60.;
    constexpr double TowerWidth = 115.0 * ModelScale;
    constexpr float PestScale=1.30f * 1.20f * float(ModelScale);
    constexpr double CreepWidth = 100.8*PestScale;
    constexpr double BuilderWidth = 285.6 * KeeperScale;
    constexpr double PreviewWidth = 109.2 * FootprintGrowth;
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
