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
    // Classic keeps its footprint. Resample the boundary mask rather than
    // shrinking the camera or changing the proportions of individual meshes.
    constexpr double PitchFactor=1.20;
    constexpr double TileGrowth = 1.20 * PitchFactor;
    constexpr double BoardGrowth = 1.30 * TileGrowth;
    constexpr double ModelScale = 1.80 * BoardGrowth;
    // Combat data and displayed ranges use the old board units. Keep reach in tiles unchanged.
    inline double CombatDistanceSquared(const FVector& A,const FVector& B)
    {
        return FVector::DistSquared2D(A,B)/(ModelScale*ModelScale);
    }
    constexpr double KeeperScale = 1.05 * BoardGrowth * 1.25 * 1.20;
    constexpr double KeeperSpeed = 845.64 * 1.75 * 1.50 * BoardGrowth;
    constexpr double PlayRadius = 10800.0 * ModelScale;
    constexpr double SoilZ = 10.0;
    constexpr double SourceCell = 128.0;
    // Independent visual scales relative to the 1.10.9 board.
    constexpr double BaseScale = 1.323;
    constexpr double FootprintGrowth = 1.15 * 1.10 * 1.20 * ModelScale;
    constexpr float MinViewWidth = 525.f;
    // Keep the pot, table, and maximum camera width fixed while scaling tile-relative pieces.
    constexpr double TileScale = BaseScale * 1.05 * FootprintGrowth;
    constexpr double BenchUnit = SourceCell * TileScale / PitchFactor;
    constexpr double Cell = SourceCell * TileScale;
    // Preserve camera framing in world units so growing the board also grows it on screen.
    constexpr float MaxViewWidth = float(78. * BenchUnit);
    constexpr double FramingUnit = Cell / BoardGrowth;
    // Keep the projected canopy out of the next lane at the gameplay camera pitch.
    constexpr double HedgeWidth = Cell;
    constexpr double SoilTop = Cell*7.8/128.;
    constexpr double CameraDownAngle = 40.;
    constexpr float GardenFov = 21.f;
    constexpr double TowerWidth = 115.0 * ModelScale;
    constexpr float PestScale=1.30f * 1.20f * 1.12f * float(ModelScale);
    constexpr double CreepWidth = 100.8*PestScale;
    constexpr double BuilderWidth = 285.6 * KeeperScale * 1.20;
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
