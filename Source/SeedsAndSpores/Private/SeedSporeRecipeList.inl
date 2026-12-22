        TArray<FString> KeptIds,RolledIds;
        for(TActorIterator<ASeedSporeTower> It(GetWorld());It;++It)
            (M->Draft.Contains(*It)?RolledIds:KeptIds).Add(It->GetTowerId());
#include "SeedSporeTouchRecipe.inl"
