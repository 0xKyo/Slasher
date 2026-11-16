// Slasher - owns the UI: HUD, pause menu (Tab) and end screen.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SlasherPlayerController.generated.h"

class USlasherHUDWidget;
class USlasherPauseWidget;
class USlasherMainMenuWidget;
class USlasherCreditsWidget;
class USoundBase;
class UAudioComponent;
class USlasherEndWidget;
class USlasherSettingsWidget;

UCLASS(Blueprintable)
class SLASHER_API ASlasherPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASlasherPlayerController();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI")
	TSubclassOf<USlasherHUDWidget> HUDWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI")
	TSubclassOf<USlasherPauseWidget> PauseWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI")
	TSubclassOf<USlasherMainMenuWidget> MainMenuWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI")
	TSubclassOf<USlasherCreditsWidget> CreditsWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI")
	TSubclassOf<USlasherEndWidget> EndWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI")
	TSubclassOf<USlasherSettingsWidget> SettingsWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "Slasher|UI")
	void OpenSettings();

	UFUNCTION(BlueprintCallable, Category = "Slasher|UI")
	void CloseSettings();

	UFUNCTION(BlueprintCallable, Category = "Slasher|UI")
	void TogglePause();

	UFUNCTION(BlueprintCallable, Category = "Slasher|UI")
	void PauseGame();

	UFUNCTION(BlueprintCallable, Category = "Slasher|UI")
	void ResumeGame();

	/** Replaces the game with the credits screen (after the final boss). */
	UFUNCTION(BlueprintCallable, Category = "Slasher|UI")
	void ShowCredits();

	/** Looping track of the main menu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI|Music")
	TObjectPtr<USoundBase> MainMenuMusic;

	/** Looping track of the credits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI|Music")
	TObjectPtr<USoundBase> CreditsMusic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|UI|Music", meta = (ClampMin = "0", ClampMax = "2"))
	float MenuMusicVolume = 1.f;

	/** Re-applies the Music / General sound settings to the menu and room music. */
	void RefreshMusicVolumes();

	/** Applies the sound options that are not per-sound (mute when unfocused) and refreshes the music. */
	void ApplyAudioSettings();

	/** Closes the main menu and starts the game. */
	UFUNCTION(BlueprintCallable, Category = "Slasher|UI")
	void StartGame();

	UFUNCTION(BlueprintCallable, Category = "Slasher|UI")
	void ShowEndScreen(bool bVictory);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void SetGameInput();
	bool ShowMainMenu();
	void PlayMenuTrack(USoundBase* Track, float FadeTime);
	void StopMenuTrack(float FadeTime);
	void StartRoomMusic();
	USlasherPauseWidget* GetActiveMenu() const;

	UPROPERTY(Transient)
	TObjectPtr<USlasherHUDWidget> HUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<USlasherPauseWidget> PauseWidget;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MenuMusicComponent;

	UPROPERTY(Transient)
	TObjectPtr<USlasherMainMenuWidget> MainMenuWidget;

	UPROPERTY(Transient)
	TObjectPtr<USlasherCreditsWidget> CreditsWidget;

	UPROPERTY(Transient)
	TObjectPtr<USlasherEndWidget> EndWidget;

	UPROPERTY(Transient)
	TObjectPtr<USlasherSettingsWidget> SettingsWidget;
};
