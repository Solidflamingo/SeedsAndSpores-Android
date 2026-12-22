#pragma once

#include "CoreMinimal.h"

// Map keys are stable across imports. Display labels follow the same growth order.
namespace SeedSporeGrades
{
    inline const TArray<FString> Keys={TEXT("Chipped"),TEXT("Flawed"),TEXT("Normal"),TEXT("Flawless"),TEXT("Perfect"),TEXT("Great")};
    inline const TArray<FString> Labels={TEXT("Tiny"),TEXT("Fertile"),TEXT("Verdant"),TEXT("Exalted"),TEXT("Ancient"),TEXT("Primordial")};
}
