#include "SlasherButton.h"

#include "SlasherUI.h"

TSharedRef<SWidget> USlasherButton::RebuildWidget()
{
	OnClicked.AddUniqueDynamic(this, &USlasherButton::PlayClickSound);
	return Super::RebuildWidget();
}

void USlasherButton::PlayClickSound()
{
	SlasherUI::PlayClick(GetOwningPlayer());
}
