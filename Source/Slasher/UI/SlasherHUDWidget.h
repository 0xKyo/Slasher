// Slasher - in-game HUD (plain UMG): hero health, room title, enemies left, boss bar and key hints.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SlasherHUDWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UPanelWidget;
class ASlasherRoom;

UCLASS(Blueprintable)
class SLASHER_API USlasherHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	/** Optional widgets: a Widget Blueprint can provide its own layout using these names. */
	UPROPERTY(BlueprintReadOnly, Category = "Slasher|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RoomText;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EnemiesText;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> BossPanel;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> BossBar;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BossNameText;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HintText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|HUD")
	FText HintMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|HUD")
	FLinearColor HealthColor = FLinearColor(0.85f, 0.1f, 0.12f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|HUD")
	FLinearColor BossColor = FLinearColor(0.55f, 0.05f, 0.65f, 1.f);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildDefaultLayout();

	TWeakObjectPtr<ASlasherRoom> Room;
};
