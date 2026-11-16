// Slasher - main menu shown once when the game launches. Same layout as the pause menu:
// Start (instead of Resume), Settings, Quit.

#pragma once

#include "CoreMinimal.h"
#include "SlasherPauseWidget.h"
#include "SlasherMainMenuWidget.generated.h"

UCLASS(Blueprintable)
class SLASHER_API USlasherMainMenuWidget : public USlasherPauseWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

protected:
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void HandleResume() override;
};
