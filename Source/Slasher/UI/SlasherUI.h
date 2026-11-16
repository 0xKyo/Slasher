// Slasher - small helpers to build plain UMG layouts from C++ (used when a widget Blueprint has no layout of its own).

#pragma once

#include "CoreMinimal.h"

class UWidgetTree;
class UTextBlock;
class UButton;
class UProgressBar;

namespace SlasherUI
{
	UTextBlock* MakeText(UWidgetTree* Tree, const FText& Text, int32 Size, const FLinearColor& Color, bool bBold = true);
	UButton* MakeButton(UWidgetTree* Tree, const FText& Label, UTextBlock*& OutLabel);
	UProgressBar* MakeBar(UWidgetTree* Tree, const FLinearColor& FillColor);

	/** Plays the menu click at the player's "Menu clicks" volume. WorldContext can be any object that has a world. */
	void PlayClick(UObject* WorldContext);
}
