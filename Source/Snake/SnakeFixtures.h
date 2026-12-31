#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UMaterialInterface;
class UProceduralMeshComponent;

// Original centimetre-scale hollow fixtures. Locations are WORLD coordinates;
// yaw rotates around their centre. X is width/length, Y is front-to-back.
// Caller owns fixtures through Owner. No asset loading or material creation.
namespace SnakeFixtures
{
void SewerPipe(AActor* Owner, USceneComponent* Root, const FVector& Centre, const FVector& Direction,
    UMaterialInterface* Concrete, UMaterialInterface* Iron, UMaterialInterface* Gasket);

struct FFixture
{
    UProceduralMeshComponent* Shell = nullptr;
    UProceduralMeshComponent* Detail = nullptr;
    UProceduralMeshComponent* Water = nullptr;
    FVector DrainCenter = FVector::ZeroVector; // at the interior floor
    FVector EmergencePoint = FVector::ZeroVector; // centre at rim height
    float ClearDrainDiameter = 18.f;
};

// RimCentre.Z is the upper counter/rim plane, not the basin floor. Do not leave
// a solid cabinet or countertop across the basin's footprint: use side panels
// or a lower cabinet whose top is below RimCentre.Z - Depth - 4.
FFixture Sink(AActor* Owner, USceneComponent* Root, const FVector& RimCentre,
    UMaterialInterface* Ceramic, UMaterialInterface* DrainMetal = nullptr,
    FVector2D Size = FVector2D(72.f,50.f), float Depth = 22.f, float Yaw = 0.f);

// FloorCentre is at floor level. Rim is 44 cm high; footprint 42 x 62 cm.
// Tank/faucet plumbing is intentionally caller-owned. Seat is an OPEN ring.
FFixture Toilet(AActor* Owner, USceneComponent* Root, const FVector& FloorCentre,
    UMaterialInterface* Ceramic, UMaterialInterface* Seat = nullptr, float Yaw = 0.f);

// FloorCentre is at floor level. 180 x 80 cm, rim 58 cm, interior floor 14 cm.
// Optional water is a correctly inset annulus at 38 cm, query/physics disabled;
// the drain remains uncovered even visually. No automatic solid top is added.
FFixture Bathtub(AActor* Owner, USceneComponent* Root, const FVector& FloorCentre,
    UMaterialInterface* Ceramic, UMaterialInterface* Water = nullptr, float Yaw = 0.f);

// Collision: the closed ceramic shell's TRIANGLES are used as simple collision
// (bUseComplexAsSimpleCollision), never a convex hull over the opening. Shells
// are fixed scene fixtures, not simulating rigid bodies. Detail/water do not
// collide. Synchronous cooking means collision exists when the call returns.
// Every fixture contains an open 18cm central bore (the agreed drain fiction).
}
