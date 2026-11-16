#include "SlasherGameInstance.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void USlasherGameInstance::ReturnToMainMenu()
{
	bMainMenuDone = false;
	RestartRun();
}

void USlasherGameInstance::RestartRun()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	UGameplayStatics::SetGamePaused(World, false);
	// Strips the "UEDPIE_0_" prefix when playing inside the editor.
	UGameplayStatics::OpenLevel(World, FName(*UGameplayStatics::GetCurrentLevelName(World, true)));
}
