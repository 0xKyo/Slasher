// Slasher - encounter controller placed once in every level: spawns the waves, tracks the
// enemies and ends the run (victory) when the last wave is dead.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SlasherRoom.generated.h"

class ASlasherCharacterBase;
class ASlasherEnemy;
class USoundBase;
class UAudioComponent;

USTRUCT(BlueprintType)
struct FSlasherSpawnEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn")
	TSubclassOf<ASlasherEnemy> EnemyClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawn", meta = (ClampMin = "1"))
	int32 Count = 1;
};

USTRUCT(BlueprintType)
struct FSlasherWave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	TArray<FSlasherSpawnEntry> Entries;

	/** Seconds to wait before this wave appears. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave")
	float DelayBefore = 1.5f;

	/** Difficulty of this wave: multipliers over the enemies' own stats. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = "0.1"))
	float HealthMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = "0.1"))
	float DamageMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wave", meta = (ClampMin = "0.1"))
	float SpeedMultiplier = 1.f;
};

UCLASS(Blueprintable)
class SLASHER_API ASlasherRoom : public AActor
{
	GENERATED_BODY()

public:
	ASlasherRoom();

	/** Name shown at the top of the HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room")
	FText RoomTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room")
	TArray<FSlasherWave> Waves;

	/** Enemies appear on a ring around this actor, between these two radii. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room")
	float SpawnMinRadius = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room")
	float SpawnMaxRadius = 1300.f;

	/** Spawns never land closer than this to the hero. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room")
	float MinSpawnDistanceFromHero = 650.f;

	/** Clearing the last wave wins the run. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room")
	bool bIsFinalRoom = false;

	/** Fraction of max health restored when the room is cleared. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room", meta = (ClampMin = "0", ClampMax = "1"))
	float HealOnClearFraction = 0.35f;

	/** Seconds after the last kill before the victory screen shows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room")
	float ClearDelay = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room")
	TObjectPtr<USoundBase> ClearSound;

	/** Background music of this room (use a looping cue). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room|Music")
	TObjectPtr<USoundBase> Music;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room|Music", meta = (ClampMin = "0", ClampMax = "2"))
	float MusicVolume = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room|Music")
	float MusicFadeInTime = 2.f;

	/** Track that takes over (cross-fade) when the boss appears. Empty keeps the room music. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room|Music")
	TObjectPtr<USoundBase> BossMusic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Room|Music")
	float MusicCrossFadeTime = 1.5f;

	/** Starts the room music (the player controller calls it once the main menu is closed). */
	UFUNCTION(BlueprintCallable, Category = "Slasher|Room|Music")
	void StartMusic();

	/** Fades the room music out (used by the credits). */
	UFUNCTION(BlueprintCallable, Category = "Slasher|Room|Music")
	void StopMusic(float FadeTime = 1.f);

	/** Re-applies MusicVolume and the player's Music / General settings to the track that is playing. */
	void RefreshMusicVolume();

	UFUNCTION(BlueprintPure, Category = "Slasher|Room")
	int32 GetEnemiesAlive() const { return EnemiesAlive; }

	/** 1-based number of the wave in progress (0 before the first one). */
	UFUNCTION(BlueprintPure, Category = "Slasher|Room")
	int32 GetCurrentWaveNumber() const { return CurrentWave + 1; }

	UFUNCTION(BlueprintPure, Category = "Slasher|Room")
	int32 GetWaveCount() const { return Waves.Num(); }

	UFUNCTION(BlueprintPure, Category = "Slasher|Room")
	bool IsCleared() const { return bCleared; }

	/** Boss currently alive in this room, if any (used by the HUD). */
	UFUNCTION(BlueprintPure, Category = "Slasher|Room")
	ASlasherEnemy* GetBoss() const { return Boss.Get(); }

	/** Blueprint hook fired when the last wave is dead. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Slasher|Room")
	void ReceiveRoomCleared();

protected:
	virtual void BeginPlay() override;

private:
	void StartWave(int32 WaveIndex);
	void SpawnWaveEnemies(int32 WaveIndex);
	bool FindSpawnLocation(FVector& OutLocation) const;
	void FinishRoom();
	void PlayTrack(USoundBase* Track, float FadeInTime);
	float GetMusicLevel() const;

	UFUNCTION()
	void HandleEnemyDied(ASlasherCharacterBase* Character);

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicComponent;

	int32 CurrentWave = -1;
	int32 EnemiesAlive = 0;
	bool bCleared = false;
	TWeakObjectPtr<ASlasherEnemy> Boss;
	FTimerHandle WaveTimer;
	FTimerHandle ClearTimer;
};
