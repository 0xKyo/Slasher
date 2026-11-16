#include "SlasherRoom.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "SlasherEnemy.h"
#include "SlasherGameMode.h"
#include "SlasherHero.h"
#include "SlasherVisualSettings.h"
#include "TimerManager.h"

ASlasherRoom::ASlasherRoom()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ASlasherRoom::BeginPlay()
{
	Super::BeginPlay();

	if (Waves.Num() > 0)
	{
		StartWave(0);
	}
	else
	{
		FinishRoom();
	}
}

void ASlasherRoom::PlayTrack(USoundBase* Track, float FadeInTime)
{
	StopMusic(FadeInTime);
	if (!Track)
	{
		return;
	}
	MusicComponent = UGameplayStatics::CreateSound2D(this, Track, GetMusicLevel(), 1.f, 0.f, nullptr, false, false);
	if (MusicComponent)
	{
		MusicComponent->bIsUISound = true;   // keeps playing while the pause menu is open
		MusicComponent->FadeIn(FMath::Max(FadeInTime, 0.01f), 1.f);   // the level is already in the component volume
	}
}

void ASlasherRoom::RefreshMusicVolume()
{
	if (MusicComponent)
	{
		MusicComponent->SetVolumeMultiplier(GetMusicLevel());
	}
}

float ASlasherRoom::GetMusicLevel() const
{
	const USlasherVisualSettings* S = USlasherVisualSettings::Get();
	// Quieter while the pause menu is open.
	const float PauseFactor = UGameplayStatics::IsGamePaused(this) ? S->PauseMusicVolume : 1.f;
	return MusicVolume * S->GetMusicGain() * PauseFactor;
}

void ASlasherRoom::StartMusic()
{
	if (!MusicComponent)
	{
		PlayTrack(Music, MusicFadeInTime);
	}
}

void ASlasherRoom::StopMusic(float FadeTime)
{
	if (MusicComponent)
	{
		MusicComponent->FadeOut(FMath::Max(FadeTime, 0.01f), 0.f);
		MusicComponent = nullptr;
	}
}

void ASlasherRoom::StartWave(int32 WaveIndex)
{
	CurrentWave = WaveIndex;
	const float Delay = FMath::Max(Waves[WaveIndex].DelayBefore * USlasherVisualSettings::Get()->WaveDelay, 0.01f);
	GetWorldTimerManager().SetTimer(WaveTimer, FTimerDelegate::CreateUObject(this, &ASlasherRoom::SpawnWaveEnemies, WaveIndex), Delay, false);
}

bool ASlasherRoom::FindSpawnLocation(FVector& OutLocation) const
{
	const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
	for (int32 Attempt = 0; Attempt < 16; ++Attempt)
	{
		const float Angle = FMath::FRandRange(0.f, 2.f * PI);
		const float Radius = FMath::FRandRange(SpawnMinRadius, SpawnMaxRadius);
		const FVector Candidate = GetActorLocation() + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Radius + FVector(0.f, 0.f, 110.f);
		OutLocation = Candidate;
		if (!Hero || FVector::Dist2D(Hero->GetActorLocation(), Candidate) >= MinSpawnDistanceFromHero)
		{
			return true;
		}
	}
	return true;
}

void ASlasherRoom::SpawnWaveEnemies(int32 WaveIndex)
{
	UWorld* World = GetWorld();
	if (!World || !Waves.IsValidIndex(WaveIndex))
	{
		return;
	}

	for (const FSlasherSpawnEntry& Entry : Waves[WaveIndex].Entries)
	{
		if (!Entry.EnemyClass)
		{
			continue;
		}
		// The player's "enemy count" option scales regular enemies; bosses always spawn as configured.
		const ASlasherEnemy* EnemyCDO = Entry.EnemyClass->GetDefaultObject<ASlasherEnemy>();
		int32 Count = Entry.Count;
		if (EnemyCDO && !EnemyCDO->bIsBoss)
		{
			Count = FMath::Max(1, FMath::RoundToInt(Entry.Count * USlasherVisualSettings::Get()->EnemyCount));
		}
		for (int32 i = 0; i < Count; ++i)
		{
			FVector Location;
			FindSpawnLocation(Location);

			const FSlasherWave& Wave = Waves[WaveIndex];
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			Params.bDeferConstruction = true;
			ASlasherEnemy* Enemy = World->SpawnActor<ASlasherEnemy>(Entry.EnemyClass, Location, FRotator::ZeroRotator, Params);
			if (Enemy)
			{
				Enemy->HealthScale = Wave.HealthMultiplier;
				Enemy->DamageScale = Wave.DamageMultiplier;
				Enemy->SpeedScale = Wave.SpeedMultiplier * USlasherVisualSettings::Get()->EnemySpeed;
				Enemy->FinishSpawning(FTransform(FRotator::ZeroRotator, Location));

				++EnemiesAlive;
				Enemy->OnDied.AddDynamic(this, &ASlasherRoom::HandleEnemyDied);
				if (Enemy->bIsBoss)
				{
					Boss = Enemy;
					if (BossMusic)
					{
						PlayTrack(BossMusic, MusicCrossFadeTime);
					}
				}
			}
		}
	}

	// A wave that spawned nothing must not block the room forever.
	if (EnemiesAlive == 0)
	{
		FinishRoom();
	}
}

void ASlasherRoom::HandleEnemyDied(ASlasherCharacterBase* Character)
{
	EnemiesAlive = FMath::Max(EnemiesAlive - 1, 0);
	if (EnemiesAlive > 0)
	{
		return;
	}

	if (Waves.IsValidIndex(CurrentWave + 1))
	{
		if (ASlasherHero* Hero = Cast<ASlasherHero>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Hero->Heal(Hero->MaxHealth * USlasherVisualSettings::Get()->HealBetweenWaves);
		}
		StartWave(CurrentWave + 1);
	}
	else
	{
		GetWorldTimerManager().SetTimer(ClearTimer, this, &ASlasherRoom::FinishRoom, FMath::Max(ClearDelay, 0.01f), false);
	}
}

void ASlasherRoom::FinishRoom()
{
	if (bCleared)
	{
		return;
	}
	bCleared = true;

	if (ASlasherHero* Hero = Cast<ASlasherHero>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Hero->Heal(Hero->MaxHealth * HealOnClearFraction);
	}

	if (ClearSound)
	{
		UGameplayStatics::PlaySound2D(this, ClearSound, USlasherVisualSettings::Get()->GetSfxGain());
	}
	ReceiveRoomCleared();

	if (bIsFinalRoom)
	{
		if (ASlasherGameMode* GM = GetWorld()->GetAuthGameMode<ASlasherGameMode>())
		{
			GM->HandleVictory();
		}
		return;
	}
}
