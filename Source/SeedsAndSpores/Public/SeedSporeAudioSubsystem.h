#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SeedSporeAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

UCLASS()
class SEEDSANDSPORES_API USeedSporeAudioSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

    UFUNCTION(BlueprintCallable, Category = "Seed and Spore Audio")
    void PlayBuildSeed();
    void GardenSound(FName Name);
    void SeedChirp(const FString& Family,int32 Tier,bool Merge);
    void BotanicalSound(FName Style, FVector Location, bool Impact, float Pitch, bool Defeat=false, FName Species=NAME_None);
    bool HasSpeciesCall(FName Species) const;
    bool HasBotanicalSounds(FName Style) const;

    UFUNCTION(BlueprintCallable, Category = "Seed and Spore Audio")
    void PlayBuildSpore();
    void PestSound(int32 Index,FVector Location,bool Defeat);
    void FadeMenuMusic();
    void BeginTitleTrack();
    void UpdateTitleIntro(float Seconds);
    void SetMenuMusic(bool Title);
    void SetBossMusic(bool Active);
    void ApplyLevels();
    int32 MusicLevel=4, EffectsLevel=5;

    UFUNCTION(BlueprintCallable, Category = "Seed and Spore Audio")
    void PlaySeedReward(int32 Tier,bool Combined);

    UFUNCTION(BlueprintCallable, Category = "Seed and Spore Audio")
    void PlaySeedAttack(FVector Location);

    UFUNCTION(BlueprintCallable, Category = "Seed and Spore Audio")
    void PlaySporeAttack(FVector Location);

    UFUNCTION(BlueprintCallable, Category = "Seed and Spore Audio")
    void PlayHit(FVector Location, bool bHeavy);

    UFUNCTION(BlueprintCallable, Category = "Seed and Spore Audio")
    void PlayWaveStart();

    UFUNCTION(BlueprintCallable, Category = "Seed and Spore Audio")
    void GroveCue(FName Name,float Gain,float Pitch=1.f);
    void PlayCreepLeak(FVector Location);

    void PlayGold();
    void PlayFinale();

private:
    TMap<FName,double> NextCue;
    TMap<FName,int32> Alternates;
    double NextDefeat=0, NextImpact=0, NextCast=0;
    void LoadSounds();
    void Play2D(FName CueName);
    void PlayAtLocation(FName CueName, const FVector& Location);

    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<USoundBase>> Sounds;

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> AmbienceComponent;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> MusicComponent;
    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> BossComponent;
    UPROPERTY(Transient)
    TArray<TObjectPtr<class USoundWave>> BattleTracks;
    UPROPERTY(Transient)
    TArray<TObjectPtr<class USoundWave>> PlantTracks;
    int32 LastBattle=INDEX_NONE,PlantTrack=INDEX_NONE;
    TArray<int32> PlantQueue,BattleQueue;
    int32 NextTrack(TArray<int32>& Queue,int32 Count,int32 Previous);
    void StartPlantTrack(float FadeSeconds);
    FRandomStream MusicRandom;
    bool BossPlaying=false;
    bool TitleMusic=false;
    bool OpeningFilter=false;
};
