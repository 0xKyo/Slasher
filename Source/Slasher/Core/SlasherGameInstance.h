// Slasher - lives for the whole session: tracks whether the main menu was already shown.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "SlasherGameInstance.generated.h"

UCLASS(Blueprintable)
class SLASHER_API USlasherGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** True once the player pressed Start on the main menu (shown once per launch). */
	UPROPERTY(BlueprintReadWrite, Category = "Slasher|Run")
	bool bMainMenuDone = false;

	/** Reloads the level with a fresh hero. */
	UFUNCTION(BlueprintCallable, Category = "Slasher|Run")
	void RestartRun();

	/** Reloads the level and shows the main menu again (used by the credits). */
	UFUNCTION(BlueprintCallable, Category = "Slasher|Run")
	void ReturnToMainMenu();
};
