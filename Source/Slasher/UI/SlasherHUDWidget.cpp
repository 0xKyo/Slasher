#include "SlasherHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Kismet/GameplayStatics.h"
#include "SlasherEnemy.h"
#include "SlasherHero.h"
#include "SlasherRoom.h"
#include "SlasherUI.h"
#include "SlasherVisualSettings.h"

#define LOCTEXT_NAMESPACE "SlasherHUD"

bool USlasherHUDWidget::Initialize()
{
	if (HintMessage.IsEmpty())
	{
		HintMessage = LOCTEXT("Hint", "WASD  Move      Mouse  Aim      LMB  Attack      Space  Dash      RMB  Roll      Tab  Pause");
	}

	const bool bResult = Super::Initialize();
	if (bResult && WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return bResult;
}

void USlasherHUDWidget::BuildDefaultLayout()
{
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Canvas;

	// ---- Hero health, bottom left.
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(460.f);
		Box->SetHeightOverride(34.f);
		HealthBar = SlasherUI::MakeBar(WidgetTree, HealthColor);
		Box->AddChild(HealthBar);

		UCanvasPanelSlot* BoxSlot = Canvas->AddChildToCanvas(Box);
		BoxSlot->SetAnchors(FAnchors(0.f, 1.f));
		BoxSlot->SetAlignment(FVector2D(0.f, 1.f));
		BoxSlot->SetPosition(FVector2D(40.f, -50.f));
		BoxSlot->SetAutoSize(true);

		HealthText = SlasherUI::MakeText(WidgetTree, FText::GetEmpty(), 22, FLinearColor::White);
		UCanvasPanelSlot* TextSlot = Canvas->AddChildToCanvas(HealthText);
		TextSlot->SetAnchors(FAnchors(0.f, 1.f));
		TextSlot->SetAlignment(FVector2D(0.f, 1.f));
		TextSlot->SetPosition(FVector2D(52.f, -54.f));
		TextSlot->SetAutoSize(true);
	}

	// ---- Room title and enemy counter, top center.
	{
		RoomText = SlasherUI::MakeText(WidgetTree, FText::GetEmpty(), 34, FLinearColor(1.f, 0.92f, 0.7f));
		UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(RoomText);
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 0.f));
		PanelSlot->SetPosition(FVector2D(0.f, 24.f));
		PanelSlot->SetAutoSize(true);

		EnemiesText = SlasherUI::MakeText(WidgetTree, FText::GetEmpty(), 22, FLinearColor::White);
		UCanvasPanelSlot* CountSlot = Canvas->AddChildToCanvas(EnemiesText);
		CountSlot->SetAnchors(FAnchors(0.5f, 0.f));
		CountSlot->SetAlignment(FVector2D(0.5f, 0.f));
		CountSlot->SetPosition(FVector2D(0.f, 72.f));
		CountSlot->SetAutoSize(true);
	}

	// ---- Boss bar, top center under the counter.
	{
		UVerticalBox* Panel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		BossPanel = Panel;

		BossNameText = SlasherUI::MakeText(WidgetTree, FText::GetEmpty(), 26, FLinearColor(1.f, 0.8f, 0.9f));
		Panel->AddChildToVerticalBox(BossNameText);

		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(760.f);
		Box->SetHeightOverride(26.f);
		BossBar = SlasherUI::MakeBar(WidgetTree, BossColor);
		Box->AddChild(BossBar);
		Panel->AddChildToVerticalBox(Box);

		UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(Panel);
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 0.f));
		PanelSlot->SetPosition(FVector2D(0.f, 116.f));
		PanelSlot->SetAutoSize(true);
		Panel->SetVisibility(ESlateVisibility::Collapsed);
	}

	// ---- Key hints, bottom right.
	{
		HintText = SlasherUI::MakeText(WidgetTree, HintMessage, 18, FLinearColor(1.f, 1.f, 1.f, 0.75f), false);
		UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(HintText);
		PanelSlot->SetAnchors(FAnchors(1.f, 1.f));
		PanelSlot->SetAlignment(FVector2D(1.f, 1.f));
		PanelSlot->SetPosition(FVector2D(-40.f, -36.f));
		PanelSlot->SetAutoSize(true);
	}
}

void USlasherHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (const ASlasherHero* Hero = Cast<ASlasherHero>(GetOwningPlayerPawn()))
	{
		if (HealthBar)
		{
			HealthBar->SetPercent(Hero->GetHealthFraction());
		}
		if (HealthText)
		{
			HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Hero->Health), FMath::CeilToInt(Hero->MaxHealth))));
		}
	}

	const USlasherVisualSettings* Settings = USlasherVisualSettings::Get();
	if (HintText)
	{
		HintText->SetVisibility(Settings->bShowControlsHint ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (EnemiesText)
	{
		EnemiesText->SetVisibility(Settings->bShowEnemyCounter ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (!Room.IsValid())
	{
		Room = Cast<ASlasherRoom>(UGameplayStatics::GetActorOfClass(this, ASlasherRoom::StaticClass()));
	}
	if (!Room.IsValid())
	{
		return;
	}

	if (RoomText)
	{
		RoomText->SetText(Room->RoomTitle);
	}
	if (EnemiesText)
	{
		if (Room->IsCleared())
		{
			EnemiesText->SetText(LOCTEXT("Cleared", "Room cleared"));
		}
		else if (Room->GetCurrentWaveNumber() >= 1 && Room->GetWaveCount() > 1)
		{
			const bool bLast = Room->GetCurrentWaveNumber() == Room->GetWaveCount();
			EnemiesText->SetText(FText::Format(
				bLast ? LOCTEXT("WaveBoss", "Final wave  -  Enemies left: {2}") : LOCTEXT("Wave", "Wave {0} / {1}  -  Enemies left: {2}"),
				FText::AsNumber(Room->GetCurrentWaveNumber()), FText::AsNumber(Room->GetWaveCount() - 1), FText::AsNumber(Room->GetEnemiesAlive())));
		}
		else
		{
			EnemiesText->SetText(FText::Format(LOCTEXT("Enemies", "Enemies left: {0}"), FText::AsNumber(Room->GetEnemiesAlive())));
		}
	}

	const ASlasherEnemy* Boss = Room->GetBoss();
	if (BossPanel)
	{
		const bool bShow = Boss && !Boss->IsDead();
		BossPanel->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bShow)
		{
			if (BossBar)
			{
				BossBar->SetPercent(Boss->GetHealthFraction());
			}
			if (BossNameText)
			{
				BossNameText->SetText(Boss->DisplayName);
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
