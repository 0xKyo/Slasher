#include "SlasherEndWidget.h"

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

#define LOCTEXT_NAMESPACE "SlasherEnd"

bool USlasherEndWidget::Initialize()
{
	if (VictoryTitle.IsEmpty())     { VictoryTitle = LOCTEXT("VictoryTitle", "VICTORY"); }
	if (VictorySubtitle.IsEmpty())  { VictorySubtitle = LOCTEXT("VictorySub", "The orc warlord has fallen."); }
	if (DefeatTitle.IsEmpty())      { DefeatTitle = LOCTEXT("DefeatTitle", "YOU DIED"); }
	if (DefeatSubtitle.IsEmpty())   { DefeatSubtitle = LOCTEXT("DefeatSub", "The run starts over from the first wave."); }
	if (RestartLabel.IsEmpty())     { RestartLabel = LOCTEXT("Restart", "Restart"); }
	if (QuitLabel.IsEmpty())        { QuitLabel = LOCTEXT("Quit", "Quit"); }

	const bool bResult = Super::Initialize();
	if (bResult && WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return bResult;
}

void USlasherEndWidget::BuildDefaultLayout()
{
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.75f));
	Dim->SetHorizontalAlignment(HAlign_Center);
	Dim->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Dim;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Dim->AddChild(Column);

	TitleText = SlasherUI::MakeText(WidgetTree, DefeatTitle, 84, FLinearColor(0.9f, 0.15f, 0.15f));
	UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(TitleText);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);

	SubtitleText = SlasherUI::MakeText(WidgetTree, DefeatSubtitle, 26, FLinearColor(1.f, 1.f, 1.f, 0.85f), false);
	UVerticalBoxSlot* SubSlot = Column->AddChildToVerticalBox(SubtitleText);
	SubSlot->SetHorizontalAlignment(HAlign_Center);
	SubSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 40.f));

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
	AddButton(RestartLabel, RestartButton);
	AddButton(QuitLabel, QuitButton);
}

void USlasherEndWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetIsFocusable(true);
	if (RestartButton)
	{
		RestartButton->OnClicked.AddUniqueDynamic(this, &USlasherEndWidget::HandleRestart);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &USlasherEndWidget::HandleQuit);
	}
	SetVictory(bShowVictory);
}

void USlasherEndWidget::SetVictory(bool bVictory)
{
	bShowVictory = bVictory;
	if (TitleText)
	{
		TitleText->SetText(bVictory ? VictoryTitle : DefeatTitle);
		TitleText->SetColorAndOpacity(FSlateColor(bVictory ? FLinearColor(1.f, 0.85f, 0.3f) : FLinearColor(0.9f, 0.15f, 0.15f)));
	}
	if (SubtitleText)
	{
		SubtitleText->SetText(bVictory ? VictorySubtitle : DefeatSubtitle);
	}
}

void USlasherEndWidget::HandleRestart()
{
	if (USlasherGameInstance* GI = GetGameInstance<USlasherGameInstance>())
	{
		GI->RestartRun();
	}
}

void USlasherEndWidget::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

#undef LOCTEXT_NAMESPACE
