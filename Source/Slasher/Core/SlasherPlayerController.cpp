#include "SlasherPlayerController.h"

#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "SlasherEndWidget.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/AudioComponent.h"
#include "Misc/App.h"
#include "SlasherCreditsWidget.h"
#include "SlasherRoom.h"
#include "SlasherVisualSettings.h"
#include "SlasherGameInstance.h"
#include "SlasherHUDWidget.h"
#include "SlasherMainMenuWidget.h"
#include "SlasherPauseWidget.h"
#include "SlasherSettingsWidget.h"

ASlasherPlayerController::ASlasherPlayerController()
{
	bShowMouseCursor = true;
	HUDWidgetClass = USlasherHUDWidget::StaticClass();
	PauseWidgetClass = USlasherPauseWidget::StaticClass();
	MainMenuWidgetClass = USlasherMainMenuWidget::StaticClass();
	CreditsWidgetClass = USlasherCreditsWidget::StaticClass();
	EndWidgetClass = USlasherEndWidget::StaticClass();
	SettingsWidgetClass = USlasherSettingsWidget::StaticClass();
}

void ASlasherPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		SetGameInput();
		ApplyAudioSettings();
		if (HUDWidgetClass)
		{
			HUDWidget = CreateWidget<USlasherHUDWidget>(this, HUDWidgetClass);
			if (HUDWidget)
			{
				HUDWidget->AddToViewport(0);
			}
		}
		if (!ShowMainMenu())
		{
			StartRoomMusic();
		}
	}
}

void ASlasherPlayerController::PlayMenuTrack(USoundBase* Track, float FadeTime)
{
	StopMenuTrack(FadeTime);
	if (!Track)
	{
		return;
	}
	MenuMusicComponent = UGameplayStatics::CreateSound2D(this, Track, MenuMusicVolume * USlasherVisualSettings::Get()->GetMusicGain(), 1.f, 0.f, nullptr, false, false);
	if (MenuMusicComponent)
	{
		MenuMusicComponent->bIsUISound = true;   // keeps playing while the game is paused
		MenuMusicComponent->FadeIn(FMath::Max(FadeTime, 0.01f), 1.f);   // the level is already in the component volume
	}
}

void ASlasherPlayerController::ApplyAudioSettings()
{
	FApp::SetUnfocusedVolumeMultiplier(USlasherVisualSettings::Get()->bMuteWhenUnfocused ? 0.f : 1.f);
	RefreshMusicVolumes();
}

void ASlasherPlayerController::RefreshMusicVolumes()
{
	if (MenuMusicComponent)
	{
		MenuMusicComponent->SetVolumeMultiplier(MenuMusicVolume * USlasherVisualSettings::Get()->GetMusicGain());
	}
	if (ASlasherRoom* Room = Cast<ASlasherRoom>(UGameplayStatics::GetActorOfClass(this, ASlasherRoom::StaticClass())))
	{
		Room->RefreshMusicVolume();
	}
}

void ASlasherPlayerController::StopMenuTrack(float FadeTime)
{
	if (MenuMusicComponent)
	{
		MenuMusicComponent->FadeOut(FMath::Max(FadeTime, 0.01f), 0.f);
		MenuMusicComponent = nullptr;
	}
}

void ASlasherPlayerController::StartRoomMusic()
{
	if (ASlasherRoom* Room = Cast<ASlasherRoom>(UGameplayStatics::GetActorOfClass(this, ASlasherRoom::StaticClass())))
	{
		Room->StartMusic();
	}
}

bool ASlasherPlayerController::ShowMainMenu()
{
	USlasherGameInstance* GI = GetGameInstance<USlasherGameInstance>();
	if (!GI || GI->bMainMenuDone || !MainMenuWidgetClass)
	{
		return false;
	}
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("SlasherSkipMenu")))
	{
		GI->bMainMenuDone = true;
		return false;
	}
#endif
	MainMenuWidget = CreateWidget<USlasherMainMenuWidget>(this, MainMenuWidgetClass);
	if (!MainMenuWidget)
	{
		return false;
	}
	MainMenuWidget->AddToViewport(10);
	UGameplayStatics::SetGamePaused(this, true);

	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(MainMenuWidget->TakeWidget());
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);

	PlayMenuTrack(MainMenuMusic, 1.5f);
	return true;
}

USlasherPauseWidget* ASlasherPlayerController::GetActiveMenu() const
{
	return MainMenuWidget ? static_cast<USlasherPauseWidget*>(MainMenuWidget) : PauseWidget.Get();
}

void ASlasherPlayerController::StartGame()
{
	if (!MainMenuWidget)
	{
		return;
	}
	if (SettingsWidget)
	{
		SettingsWidget->RemoveFromParent();
		SettingsWidget = nullptr;
	}
	MainMenuWidget->RemoveFromParent();
	MainMenuWidget = nullptr;
	if (USlasherGameInstance* GI = GetGameInstance<USlasherGameInstance>())
	{
		GI->bMainMenuDone = true;
	}
	UGameplayStatics::SetGamePaused(this, false);
	SetGameInput();

	StopMenuTrack(1.0f);
	StartRoomMusic();
}

void ASlasherPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		FInputKeyBinding& Binding = InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ASlasherPlayerController::PauseGame);
		Binding.bExecuteWhenPaused = true;
	}
}

void ASlasherPlayerController::SetGameInput()
{
	bShowMouseCursor = true;
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen);
	SetInputMode(Mode);
}

void ASlasherPlayerController::TogglePause()
{
	if (IsPaused())
	{
		ResumeGame();
	}
	else
	{
		PauseGame();
	}
}

void ASlasherPlayerController::PauseGame()
{
	// No pause menu on top of the end screen or when already paused.
	if (IsPaused() || EndWidget || CreditsWidget || MainMenuWidget || !PauseWidgetClass)
	{
		return;
	}

	PauseWidget = CreateWidget<USlasherPauseWidget>(this, PauseWidgetClass);
	if (!PauseWidget)
	{
		return;
	}
	PauseWidget->AddToViewport(10);
	UGameplayStatics::SetGamePaused(this, true);
	RefreshMusicVolumes();

	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(PauseWidget->TakeWidget());
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
}

void ASlasherPlayerController::OpenSettings()
{
	USlasherPauseWidget* Menu = GetActiveMenu();
	if (!Menu || SettingsWidget || !SettingsWidgetClass)
	{
		return;
	}
	SettingsWidget = CreateWidget<USlasherSettingsWidget>(this, SettingsWidgetClass);
	if (!SettingsWidget)
	{
		return;
	}
	Menu->SetVisibility(ESlateVisibility::Collapsed);
	SettingsWidget->AddToViewport(11);

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(SettingsWidget->TakeWidget());
	SetInputMode(Mode);
}

void ASlasherPlayerController::CloseSettings()
{
	if (SettingsWidget)
	{
		SettingsWidget->RemoveFromParent();
		SettingsWidget = nullptr;
	}
	if (USlasherPauseWidget* Menu = GetActiveMenu())
	{
		Menu->SetVisibility(ESlateVisibility::Visible);
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Menu->TakeWidget());
		SetInputMode(Mode);
	}
}

void ASlasherPlayerController::ResumeGame()
{
	if (SettingsWidget)
	{
		SettingsWidget->RemoveFromParent();
		SettingsWidget = nullptr;
	}
	if (PauseWidget)
	{
		PauseWidget->RemoveFromParent();
		PauseWidget = nullptr;
	}
	UGameplayStatics::SetGamePaused(this, false);
	SetGameInput();
	RefreshMusicVolumes();
}

void ASlasherPlayerController::ShowCredits()
{
	if (CreditsWidget || !CreditsWidgetClass)
	{
		return;
	}
	CreditsWidget = CreateWidget<USlasherCreditsWidget>(this, CreditsWidgetClass);
	if (!CreditsWidget)
	{
		return;
	}
	if (HUDWidget)
	{
		HUDWidget->RemoveFromParent();
	}
	if (ASlasherRoom* Room = Cast<ASlasherRoom>(UGameplayStatics::GetActorOfClass(this, ASlasherRoom::StaticClass())))
	{
		Room->StopMusic(1.0f);
	}
	PlayMenuTrack(CreditsMusic, 2.0f);
	CreditsWidget->AddToViewport(30);
	UGameplayStatics::SetGamePaused(this, true);

	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(CreditsWidget->TakeWidget());
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
}

void ASlasherPlayerController::ShowEndScreen(bool bVictory)
{
	if (bVictory)
	{
		ShowCredits();
		return;
	}
	if (EndWidget || !EndWidgetClass)
	{
		return;
	}

	EndWidget = CreateWidget<USlasherEndWidget>(this, EndWidgetClass);
	if (!EndWidget)
	{
		return;
	}
	EndWidget->SetVictory(bVictory);
	EndWidget->AddToViewport(20);
	UGameplayStatics::SetGamePaused(this, true);

	bShowMouseCursor = true;
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(EndWidget->TakeWidget());
	SetInputMode(Mode);
}
