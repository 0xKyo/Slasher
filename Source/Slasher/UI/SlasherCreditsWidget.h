// Slasher - credits screen shown after the final boss. Buttons: Quit, Main Menu.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SlasherCreditsWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS(Blueprintable)
class SLASHER_API USlasherCreditsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Credits", meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Credits", meta = (BindWidgetOptional))
	TObjectPtr<UButton> MainMenuButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Credits")
	FText TitleMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Credits")
	FText GameByLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Credits")
	FText SpecialThanksLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Credits")
	FText QuitLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Credits")
	FText MainMenuLabel;

protected:
	virtual void NativeConstruct() override;

private:
	void BuildDefaultLayout();

	UFUNCTION()
	void HandleQuit();

	UFUNCTION()
	void HandleMainMenu();
};
