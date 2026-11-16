#include "SlasherGameMode.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "SlasherPlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"

ASlasherGameMode::ASlasherGameMode()
{
	// DefaultPawnClass / PlayerControllerClass are set in BP_SlasherGameMode.
	PlayerControllerClass = ASlasherPlayerController::StaticClass();
}

void ASlasherGameMode::HandleHeroDied()
{
	UE_LOG(LogTemp, Log, TEXT("Slasher: hero died"));
	FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &ASlasherGameMode::ShowEndScreen, false);
	GetWorldTimerManager().SetTimer(EndScreenTimer, Delegate, FMath::Max(DefeatScreenDelay, 0.01f), false);
}

void ASlasherGameMode::HandleVictory()
{
	UE_LOG(LogTemp, Log, TEXT("Slasher: victory"));
	FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &ASlasherGameMode::ShowEndScreen, true);
	GetWorldTimerManager().SetTimer(EndScreenTimer, Delegate, FMath::Max(VictoryScreenDelay, 0.01f), false);
}

void ASlasherGameMode::ShowEndScreen(bool bVictory)
{
	if (ASlasherPlayerController* PC = Cast<ASlasherPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PC->ShowEndScreen(bVictory);
	}
}

void ASlasherGameMode::BeginPlay()
{
	Super::BeginPlay();

#if !UE_BUILD_SHIPPING
	// Development helpers driven by real time (they keep working while the game is paused).
	FString Shots;
	if (FParse::Value(FCommandLine::Get(), TEXT("SlasherShots="), Shots))
	{
		FParse::Value(FCommandLine::Get(), TEXT("SlasherShotDir="), DebugShotDir);
		TArray<FString> Times;
		Shots.ParseIntoArray(Times, TEXT("_"));
		for (int32 i = 0; i < Times.Num(); ++i)
		{
			const float Delay = FCString::Atof(*Times[i]);
			TWeakObjectPtr<ASlasherGameMode> Weak(this);
			UE_LOG(LogTemp, Warning, TEXT("SlasherShot scheduled #%d in %.1fs"), i, Delay);
			FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak, i](float) -> bool
			{
				UE_LOG(LogTemp, Warning, TEXT("SlasherShot ticker #%d fired, gamemode valid=%d"), i, Weak.IsValid() ? 1 : 0);
				if (Weak.IsValid())
				{
					Weak->TakeDebugShot(i);
				}
				return false;
			}), Delay);
		}
	}
	float OpenSettingsAt = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("SlasherOpenSettings="), OpenSettingsAt))
	{
		TWeakObjectPtr<ASlasherGameMode> Weak(this);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak](float) -> bool
		{
			if (Weak.IsValid())
			{
				if (ASlasherPlayerController* PC = Cast<ASlasherPlayerController>(UGameplayStatics::GetPlayerController(Weak.Get(), 0)))
				{
					PC->PauseGame();
					PC->OpenSettings();
				}
			}
			return false;
		}), OpenSettingsAt);
	}
	float QuitAt = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("SlasherQuitAt="), QuitAt))
	{
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float) -> bool
		{
			FPlatformMisc::RequestExit(false);
			return false;
		}), QuitAt);
	}
#endif
}

void ASlasherGameMode::TakeDebugShot(int32 Index)
{
#if !UE_BUILD_SHIPPING
	const FString Path = FString::Printf(TEXT("%s/shot_%d.png"), *DebugShotDir, Index);
	UE_LOG(LogTemp, Warning, TEXT("SlasherShot %d (world time %.2f, paused=%d) -> %s"), Index, GetWorld()->GetTimeSeconds(), GetWorld()->IsPaused() ? 1 : 0, *Path);
	FScreenshotRequest::Reset();
	FScreenshotRequest::RequestScreenshot(Path, true, false);
#endif
}
