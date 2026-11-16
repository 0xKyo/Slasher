// Slasher - rules of the game: what happens when the hero dies or the boss falls.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SlasherGameMode.generated.h"

UCLASS(Blueprintable)
class SLASHER_API ASlasherGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASlasherGameMode();

	/** Called by the hero when it dies. */
	UFUNCTION(BlueprintCallable, Category = "Slasher|Game")
	void HandleHeroDied();

	/** Called by the final room when the boss is dead. */
	UFUNCTION(BlueprintCallable, Category = "Slasher|Game")
	void HandleVictory();

	/** Seconds between the hero's death and the end screen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Game")
	float DefeatScreenDelay = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Game")
	float VictoryScreenDelay = 1.5f;

protected:
	virtual void BeginPlay() override;

private:
	void ShowEndScreen(bool bVictory);

	/** Development only: -SlasherShots=2_5_9 -SlasherShotDir=C:/dir -SlasherQuitAt=12 */
	void TakeDebugShot(int32 Index);
	FString DebugShotDir;

	FTimerHandle EndScreenTimer;
};
