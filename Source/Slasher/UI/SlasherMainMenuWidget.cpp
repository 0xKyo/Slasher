#include "SlasherMainMenuWidget.h"

#include "SlasherPlayerController.h"

#define LOCTEXT_NAMESPACE "SlasherMainMenu"

bool USlasherMainMenuWidget::Initialize()
{
	// Set before Super so the pause widget keeps these instead of its own defaults.
	if (TitleMessage.IsEmpty()) { TitleMessage = LOCTEXT("Title", "SLASHER"); }
	if (ResumeLabel.IsEmpty())  { ResumeLabel = LOCTEXT("Start", "Start"); }
	DimOpacity = 0.88f;
	return Super::Initialize();
}

FReply USlasherMainMenuWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// Bypass the pause widget's Tab-to-resume: Tab does nothing here.
	return UUserWidget::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void USlasherMainMenuWidget::HandleResume()
{
	if (ASlasherPlayerController* PC = Cast<ASlasherPlayerController>(GetOwningPlayer()))
	{
		PC->StartGame();
	}
}

#undef LOCTEXT_NAMESPACE
