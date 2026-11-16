#include "SlasherPauseWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "SlasherPlayerController.h"
#include "SlasherUI.h"

#define LOCTEXT_NAMESPACE "SlasherPause"

bool USlasherPauseWidget::Initialize()
{
	if (TitleMessage.IsEmpty())  { TitleMessage = LOCTEXT("Title", "PAUSED"); }
	if (ResumeLabel.IsEmpty())   { ResumeLabel = LOCTEXT("Resume", "Resume"); }
	if (SettingsLabel.IsEmpty()) { SettingsLabel = LOCTEXT("Settings", "Settings"); }
	if (QuitLabel.IsEmpty())     { QuitLabel = LOCTEXT("Quit", "Quit"); }

	const bool bResult = Super::Initialize();
	if (bResult && WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return bResult;
}

void USlasherPauseWidget::BuildDefaultLayout()
{
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, DimOpacity));
	Dim->SetHorizontalAlignment(HAlign_Center);
	Dim->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Dim;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Dim->AddChild(Column);

	TitleText = SlasherUI::MakeText(WidgetTree, TitleMessage, 64, FLinearColor(1.f, 0.92f, 0.7f));
	UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(TitleText);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 36.f));

	UTextBlock* Label = nullptr;

	auto AddButton = [&](const FText& Text, TObjectPtr<UButton>& OutButton)
	{
		OutButton = SlasherUI::MakeButton(WidgetTree, Text, Label);
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(340.f);
		Box->SetHeightOverride(66.f);
		Box->AddChild(OutButton);
		UVerticalBoxSlot* BoxSlot = Column->AddChildToVerticalBox(Box);
		BoxSlot->SetHorizontalAlignment(HAlign_Center);
		BoxSlot->SetPadding(FMargin(0.f, 8.f));
	};

	AddButton(ResumeLabel, ResumeButton);
	AddButton(SettingsLabel, SettingsButton);
	AddButton(QuitLabel, QuitButton);
}

void USlasherPauseWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetIsFocusable(true);
	if (ResumeButton)
	{
		ResumeButton->OnClicked.AddUniqueDynamic(this, &USlasherPauseWidget::HandleResume);
	}
	if (SettingsButton)
	{
		SettingsButton->OnClicked.AddUniqueDynamic(this, &USlasherPauseWidget::HandleSettings);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &USlasherPauseWidget::HandleQuit);
	}
}

FReply USlasherPauseWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Tab && !InKeyEvent.IsRepeat())
	{
		HandleResume();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void USlasherPauseWidget::HandleResume()
{
	if (ASlasherPlayerController* PC = Cast<ASlasherPlayerController>(GetOwningPlayer()))
	{
		PC->ResumeGame();
	}
}

void USlasherPauseWidget::HandleSettings()
{
	if (ASlasherPlayerController* PC = Cast<ASlasherPlayerController>(GetOwningPlayer()))
	{
		PC->OpenSettings();
	}
}

void USlasherPauseWidget::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

#undef LOCTEXT_NAMESPACE
