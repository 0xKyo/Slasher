#include "SlasherUI.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "SlasherButton.h"
#include "SlasherVisualSettings.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"

namespace SlasherUI
{
	UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size, const FLinearColor& Color, bool bBold)
	{
		UTextBlock* Block = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetText(Text);
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
		Block->SetShadowOffset(FVector2D(2.f, 2.f));
		Block->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));
		return Block;
	}

	UButton* MakeButton(UWidgetTree* Tree, const FText& Label, UTextBlock*& OutLabel)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(USlasherButton::StaticClass());
		Button->SetBackgroundColor(FLinearColor(0.16f, 0.16f, 0.22f, 1.f));

		OutLabel = MakeText(Tree, Label, 28, FLinearColor::White);
		OutLabel->SetJustification(ETextJustify::Center);
		Button->AddChild(OutLabel);
		return Button;
	}

	void PlayClick(UObject* WorldContext)
	{
		static TWeakObjectPtr<USoundBase> Click;
		if (!Click.IsValid())
		{
			Click = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/UI_Click.UI_Click"));
		}
		if (WorldContext && Click.IsValid())
		{
			UGameplayStatics::PlaySound2D(WorldContext, Click.Get(), USlasherVisualSettings::Get()->GetUiGain());
		}
	}

	UProgressBar* MakeBar(UWidgetTree* Tree, const FLinearColor& FillColor)
	{
		UProgressBar* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		Bar->SetPercent(1.f);
		Bar->SetFillColorAndOpacity(FillColor);
		return Bar;
	}
}
