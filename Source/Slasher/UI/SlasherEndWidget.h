// Slasher - end of run screen (plain UMG): "YOU DIED" or "VICTORY" with Restart / Quit.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SlasherEndWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS(Blueprintable)
class SLASHER_API USlasherEndWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	/** Switches the texts between the victory and defeat versions. */
	UFUNCTION(BlueprintCallable, Category = "Slasher|End")
	void SetVictory(bool bVictory);

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|End", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|End", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SubtitleText;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|End", meta = (BindWidgetOptional))
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|End", meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|End")
	FText VictoryTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|End")
	FText VictorySubtitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|End")
	FText DefeatTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|End")
	FText DefeatSubtitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|End")
	FText RestartLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|End")
	FText QuitLabel;

protected:
	virtual void NativeConstruct() override;

private:
	void BuildDefaultLayout();

	UFUNCTION()
	void HandleRestart();

	UFUNCTION()
	void HandleQuit();

	bool bShowVictory = false;
};
