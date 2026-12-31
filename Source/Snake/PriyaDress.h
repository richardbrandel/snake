#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;
class USkeletalMeshComponent;

namespace PriyaDress
{
    UProceduralMeshComponent* Create(USkeletalMeshComponent* Body);
    void Update(UProceduralMeshComponent* Dress, USkeletalMeshComponent* Body);
    FVector RightHem(UProceduralMeshComponent* Dress);
}
