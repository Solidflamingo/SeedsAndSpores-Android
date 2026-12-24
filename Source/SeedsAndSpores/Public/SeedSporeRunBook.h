#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "SeedSporeRunBook.generated.h"

USTRUCT()
struct FSeedSporeResult
{
    GENERATED_BODY()
    UPROPERTY() FString Date;
    UPROPERTY() FString Mode;
    UPROPERTY() FString Photo;
    UPROPERTY() bool Won=false;
    UPROPERTY() int32 Wave=0;
    UPROPERTY() int32 Cleared=0;
    UPROPERTY() int32 Bugs=0;
    UPROPERTY() int64 Damage=0;
    UPROPERTY() TArray<FString> Plants;
    UPROPERTY() TArray<FString> Seeds;
    UPROPERTY() TArray<FString> Spores;
    int64 Points() const {return Damage+10LL*Bugs+100LL*Cleared;}
};

UCLASS()
class USeedSporeRunBook : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() TArray<FSeedSporeResult> Games;
    int64 Best(const FString& Mode) const
    {
        int64 High=0;
        for(const auto& G:Games)if(G.Mode==Mode)High=FMath::Max(High,G.Points());
        return High;
    }
};
