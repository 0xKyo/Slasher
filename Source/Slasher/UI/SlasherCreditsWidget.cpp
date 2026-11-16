#include "SlasherCreditsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/KismetSystemLibrary.h"
#include "SlasherGameInstance.h"
#include "SlasherUI.h"

#define LOCTEXT_NAMESPACE "SlasherCredits"

bool USlasherCreditsWidget::Initialize()
{
	if (TitleMessage.IsEmpty())      { TitleMessage = LOCTEXT("Title", "CREDITS"); }
	if (GameByLine.IsEmpty())        { GameByLine = FText::FromString(TEXT("Game by: Sebastián Mateo")); }
	if (SpecialThanksLine.IsEmpty()) { SpecialThanksLine = LOCTEXT("Thanks", "Special Thanks: Claude"); }
	if (QuitLabel.IsEmpty())         { QuitLabel = LOCTEXT("Quit", "Quit"); }
	if (MainMenuLabel.IsEmpty())     { MainMenuLabel = LOCTEXT("MainMenu", "Main Menu"); }

	const bool bResult = Super::Initialize();
	if (bResult && WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return bResult;
}

void USlasherCreditsWidget::BuildDefaultLayout()
{
	// Opaque background: the credits replace the game scene.
	UBorder* Bg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Bg->SetBrushColor(FLinearColor(0.02f, 0.f, 0.f, 1.f));
	Bg->SetHorizontalAlignment(HAlign_Center);
	Bg->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Bg;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Bg->AddChild(Column);

	UTextBlock* Title = SlasherUI::MakeText(WidgetTree, TitleMessage, 72, FLinearColor(1.f, 0.85f, 0.3f));
	UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(Title);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 48.f));

	UTextBlock* By = SlasherUI::MakeText(WidgetTree, GameByLine, 34, FLinearColor(1.f, 1.f, 1.f, 0.92f), false);
	UVerticalBoxSlot* BySlot = Column->AddChildToVerticalBox(By);
	BySlot->SetHorizontalAlignment(HAlign_Center);
	BySlot->SetPadding(FMargin(0.f, 6.f));

	UTextBlock* Thanks = SlasherUI::MakeText(WidgetTree, SpecialThanksLine, 34, FLinearColor(1.f, 1.f, 1.f, 0.92f), false);
	UVerticalBoxSlot* ThanksSlot = Column->AddChildToVerticalBox(Thanks);
	ThanksSlot->SetHorizontalAlignment(HAlign_Center);
	ThanksSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 56.f));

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
	AddButton(MainMenuLabel, MainMenuButton);
	AddButton(QuitLabel, QuitButton);
}

void USlasherCreditsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetIsFocusable(true);
	if (MainMenuButton)
	{
		MainMenuButton->OnClicked.AddUniqueDynamic(this, &USlasherCreditsWidget::HandleMainMenu);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &USlasherCreditsWidget::HandleQuit);
	}
}

void USlasherCreditsWidget::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void USlasherCreditsWidget::HandleMainMenu()
{
	if (USlasherGameInstance* GI = GetGameInstance<USlasherGameInstance>())
	{
		GI->ReturnToMainMenu();
	}
}

#undef LOCTEXT_NAMESPACE
