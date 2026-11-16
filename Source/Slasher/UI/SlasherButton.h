// Slasher - button that plays the menu click sound when pressed. All menu buttons use it (see SlasherUI::MakeButton).

#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "SlasherButton.generated.h"

UCLASS()
class SLASHER_API USlasherButton : public UButton
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION()
	void PlayClickSound();
};
