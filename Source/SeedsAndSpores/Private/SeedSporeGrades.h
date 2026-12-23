#pragma once

#include "CoreMinimal.h"

// Map keys are stable across imports. Display labels follow the same growth order.
namespace SeedSporeGrades
{
    inline const TArray<FString> Keys={TEXT("Chipped"),TEXT("Flawed"),TEXT("Normal"),TEXT("Flawless"),TEXT("Perfect"),TEXT("Great")};
    inline const TArray<FString> Labels={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Mythic"),TEXT("Ancient")};
}
