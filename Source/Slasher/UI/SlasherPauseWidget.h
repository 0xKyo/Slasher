// Slasher - pause menu (plain UMG). Tab opens and closes it; buttons: Resume, Quit.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SlasherPauseWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS(Blueprintable)
class SLASHER_API USlasherPauseWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Pause", meta = (BindWidgetOptional))
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Pause", meta = (BindWidgetOptional))
	TObjectPtr<UButton> SettingsButton;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Pause", meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Pause", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Pause")
	FText TitleMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Pause")
	FText ResumeLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Pause")
	FText SettingsLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Pause")
	FText QuitLabel;

	/** Opacity of the dark backdrop behind the buttons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Pause")
	float DimOpacity = 0.68f;

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** First button action: Resume here, Start in the main menu. */
	UFUNCTION()
	virtual void HandleResume();

private:
	void BuildDefaultLayout();

	UFUNCTION()
	void HandleSettings();

	UFUNCTION()
	void HandleQuit();
};
