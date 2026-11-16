// Slasher - settings menu (plain UMG). Built from a table of options, grouped in tabs:
// Visual, Gameplay, Sound, Display and Controls. Every option is a slider, toggle, choice button or key binding.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InputCoreTypes.h"
#include "SlasherSettingsWidget.generated.h"

class UButton;
class UCheckBox;
class USlider;
class UTextBlock;
class UWidgetSwitcher;
class USlasherSettingsWidget;

/** Small relay object: one per option widget, so a shared handler knows which option fired. */
UCLASS()
class SLASHER_API USlasherOptionBinding : public UObject
{
	GENERATED_BODY()

public:
	enum class EKind : uint8 { Option, Tab };

	EKind Kind = EKind::Option;
	int32 Index = INDEX_NONE;
	TWeakObjectPtr<USlasherSettingsWidget> Owner;

	UFUNCTION()
	void OnSlider(float Value);

	UFUNCTION()
	void OnSliderEnd();

	UFUNCTION()
	void OnCheck(bool bChecked);

	UFUNCTION()
	void OnClick();
};

UCLASS(Blueprintable)
class SLASHER_API USlasherSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Settings", meta = (BindWidgetOptional))
	TObjectPtr<UWidgetSwitcher> TabSwitcher;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Settings", meta = (BindWidgetOptional))
	TObjectPtr<UButton> ResetButton;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Settings", meta = (BindWidgetOptional))
	TObjectPtr<UButton> BackButton;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Settings")
	FText TitleMessage;

	// Used by USlasherOptionBinding.
	void HandleOptionValue(int32 Index, float Value);
	void HandleOptionClick(int32 Index);
	void HandleOptionSliderEnd(int32 Index);
	void SetPage(int32 Index);

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	enum class EType : uint8 { Header, Info, Slider, Toggle, Choice, Key };
	enum class EFormat : uint8 { Percent, Integer, Pixels };
	enum class EApply : uint8 { None, Hero, Audio, Display };

	struct FOption
	{
		EType Type = EType::Header;
		FText Label;
		float Min = 0.f;
		float Max = 1.f;
		float Step = 0.01f;
		EFormat Format = EFormat::Percent;
		TArray<FText> Choices;
		TFunction<float()> Get;
		TFunction<void(float)> Set;
		TFunction<FText()> Text;      // Info rows
		FKey* KeyPtr = nullptr;       // Key rows
		EApply Apply = EApply::None;
		int32 PreviewKind = -1;       // >= 0: plays a sound sample when a slider is released

		TWeakObjectPtr<USlider> Slider;
		TWeakObjectPtr<UTextBlock> Value;
		TWeakObjectPtr<UCheckBox> Check;
		TWeakObjectPtr<UTextBlock> ButtonLabel;
	};

	void BuildOptions();
	void BuildDefaultLayout();
	void RefreshFromSettings();
	void ApplyOption(EApply Apply);
	void SaveAndClose();

	UFUNCTION()
	void HandleReset();

	UFUNCTION()
	void HandleBack();

	TArray<FOption> Options;
	TArray<FText> PageNames;
	TArray<TWeakObjectPtr<UButton>> TabButtons;
	TArray<int32> OptionPage;     // page of each option
	int32 ListeningIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USlasherOptionBinding>> Bindings;
};
