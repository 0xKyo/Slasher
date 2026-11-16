#include "SlasherSettingsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SlasherHero.h"
#include "SlasherPlayerController.h"
#include "SlasherUI.h"
#include "SlasherVisualSettings.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "SlasherSettings"

// ------------------------------------------------------------------ binding relay

void USlasherOptionBinding::OnSlider(float Value)
{
	if (USlasherSettingsWidget* W = Owner.Get()) { W->HandleOptionValue(Index, Value); }
}

void USlasherOptionBinding::OnSliderEnd()
{
	if (USlasherSettingsWidget* W = Owner.Get()) { W->HandleOptionSliderEnd(Index); }
}

void USlasherOptionBinding::OnCheck(bool bChecked)
{
	if (const USlasherSettingsWidget* W = Owner.Get()) { SlasherUI::PlayClick(W->GetOwningPlayer()); }
	if (USlasherSettingsWidget* W = Owner.Get()) { W->HandleOptionValue(Index, bChecked ? 1.f : 0.f); }
}

void USlasherOptionBinding::OnClick()
{
	if (USlasherSettingsWidget* W = Owner.Get())
	{
		if (Kind == EKind::Tab) { W->SetPage(Index); }
		else { W->HandleOptionClick(Index); }
	}
}

// ------------------------------------------------------------------ the option table

namespace
{
	constexpr int32 UiPreviewKind = 100;   // slider preview id for the menu click (the others are ESlasherSoundKind values)

	UGameUserSettings* GetDisplaySettings()
	{
		return GEngine ? GEngine->GetGameUserSettings() : nullptr;
	}

	const TArray<FIntPoint>& Resolutions()
	{
		static const TArray<FIntPoint> List = { FIntPoint(1280, 720), FIntPoint(1366, 768), FIntPoint(1600, 900), FIntPoint(1920, 1080), FIntPoint(2560, 1440), FIntPoint(3840, 2160) };
		return List;
	}

	const TArray<int32>& FpsLimits()
	{
		static const TArray<int32> List = { 0, 30, 60, 90, 120, 144, 240 };
		return List;
	}
}

void USlasherSettingsWidget::BuildOptions()
{
	USlasherVisualSettings* S = USlasherVisualSettings::Get();
	int32 Page = -1;

	auto NewPage = [&](const FText& Name) { PageNames.Add(Name); ++Page; };
	auto Push = [&](FOption&& O) { OptionPage.Add(Page); Options.Add(MoveTemp(O)); };
	auto Header = [&](const FText& Label)
	{
		FOption O; O.Type = EType::Header; O.Label = Label; Push(MoveTemp(O));
	};
	auto Info = [&](TFunction<FText()> Text)
	{
		FOption O; O.Type = EType::Info; O.Text = Text; Push(MoveTemp(O));
	};
	auto SliderRow = [&](const FText& Label, float& Ref, float Min, float Max, float Step, EFormat Format, EApply Apply = EApply::None, int32 Preview = -1)
	{
		FOption O; O.Type = EType::Slider; O.Label = Label; O.Min = Min; O.Max = Max; O.Step = Step; O.Format = Format;
		O.Get = [&Ref]() { return Ref; };
		O.Set = [&Ref](float V) { Ref = V; };
		O.Apply = Apply; O.PreviewKind = Preview;
		Push(MoveTemp(O));
	};
	auto ToggleRow = [&](const FText& Label, bool& Ref, EApply Apply = EApply::None)
	{
		FOption O; O.Type = EType::Toggle; O.Label = Label;
		O.Get = [&Ref]() { return Ref ? 1.f : 0.f; };
		O.Set = [&Ref](float V) { Ref = V > 0.5f; };
		O.Apply = Apply;
		Push(MoveTemp(O));
	};
	auto ChoiceRow = [&](const FText& Label, TArray<FText> Choices, TFunction<float()> Get, TFunction<void(float)> Set, EApply Apply = EApply::None)
	{
		FOption O; O.Type = EType::Choice; O.Label = Label; O.Choices = MoveTemp(Choices); O.Get = Get; O.Set = Set; O.Apply = Apply;
		Push(MoveTemp(O));
	};
	auto KeyRow = [&](const FText& Label, FKey& Ref)
	{
		FOption O; O.Type = EType::Key; O.Label = Label; O.KeyPtr = &Ref;
		Push(MoveTemp(O));
	};

	// ---- Visual
	NewPage(LOCTEXT("VisualTab", "Visual"));
	Header(LOCTEXT("VignetteHeader", "Vignette"));
	SliderRow(LOCTEXT("Strength", "Strength"), S->VignetteStrength, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::Hero);
	SliderRow(LOCTEXT("Size", "Clear area size"), S->VignetteSize, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::Hero);
	SliderRow(LOCTEXT("Softness", "Softness"), S->VignetteSoftness, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::Hero);
	Header(LOCTEXT("CellHeader", "Cell shading"));
	SliderRow(LOCTEXT("Outline", "Outline thickness"), S->OutlineThickness, 0.f, 3.f, 0.1f, EFormat::Pixels, EApply::Hero);
	SliderRow(LOCTEXT("Bands", "Light steps"), S->ColorBands, 2.f, 8.f, 1.f, EFormat::Integer, EApply::Hero);
	SliderRow(LOCTEXT("Saturation", "Saturation"), S->Saturation, 0.5f, 2.f, 0.01f, EFormat::Percent, EApply::Hero);
	SliderRow(LOCTEXT("Tint", "Underworld red tint"), S->UnderworldTint, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::Hero);
	Header(LOCTEXT("ImageHeader", "Image and camera"));
	SliderRow(LOCTEXT("Brightness", "Brightness"), S->Brightness, 0.5f, 1.5f, 0.01f, EFormat::Percent, EApply::Hero);
	SliderRow(LOCTEXT("Contrast", "Contrast"), S->Contrast, 0.5f, 1.5f, 0.01f, EFormat::Percent, EApply::Hero);
	SliderRow(LOCTEXT("Zoom", "Camera distance"), S->CameraZoom, 0.6f, 1.5f, 0.01f, EFormat::Percent, EApply::Hero);
	Header(LOCTEXT("EffectsHeader", "Effects"));
	ToggleRow(LOCTEXT("ShowBlood", "Show blood"), S->bShowBlood);
	SliderRow(LOCTEXT("BloodAmount", "Blood size"), S->BloodAmount, 0.f, 2.f, 0.01f, EFormat::Percent);
	ToggleRow(LOCTEXT("ShowTrail", "Sword trail"), S->bShowWeaponTrail, EApply::Hero);
	Header(LOCTEXT("HudHeader", "HUD"));
	ToggleRow(LOCTEXT("ShowHints", "Controls hint"), S->bShowControlsHint);
	ToggleRow(LOCTEXT("ShowCounter", "Wave and enemy counter"), S->bShowEnemyCounter);

	// ---- Gameplay
	NewPage(LOCTEXT("GameplayTab", "Gameplay"));
	Header(LOCTEXT("DifficultyHeader", "Difficulty"));
	ChoiceRow(LOCTEXT("Difficulty", "Difficulty"),
		{ LOCTEXT("Easy", "Easy"), LOCTEXT("Normal", "Normal"), LOCTEXT("Hard", "Hard"), LOCTEXT("Custom", "Custom") },
		[S]() { return static_cast<float>(static_cast<uint8>(S->Difficulty)); },
		[S](float V) { S->Difficulty = static_cast<ESlasherDifficulty>(FMath::Clamp(FMath::RoundToInt(V), 0, 3)); });
	Info([S]() -> FText
	{
		switch (S->Difficulty)
		{
		case ESlasherDifficulty::Easy: return LOCTEXT("EasyDesc", "Easy: you have more health, and enemies have less health and hit softer.");
		case ESlasherDifficulty::Hard: return LOCTEXT("HardDesc", "Hard: enemies have more health and hit much harder.");
		case ESlasherDifficulty::Custom: return LOCTEXT("CustomDesc", "Custom: uses the three multipliers below.");
		default: return LOCTEXT("NormalDesc", "Normal: the intended experience.");
		}
	});
	Header(LOCTEXT("CustomHeader", "Custom difficulty (used when Difficulty is Custom)"));
	SliderRow(LOCTEXT("CustomHero", "Hero health"), S->CustomHeroHealth, 0.25f, 3.f, 0.05f, EFormat::Percent);
	SliderRow(LOCTEXT("CustomEnemyHp", "Enemy health"), S->CustomEnemyHealth, 0.25f, 3.f, 0.05f, EFormat::Percent);
	SliderRow(LOCTEXT("CustomEnemyDmg", "Enemy damage"), S->CustomEnemyDamage, 0.25f, 3.f, 0.05f, EFormat::Percent);
	Header(LOCTEXT("TuningHeader", "Tuning (always applied)"));
	SliderRow(LOCTEXT("HeroDamage", "Your damage"), S->HeroDamage, 0.25f, 4.f, 0.05f, EFormat::Percent);
	SliderRow(LOCTEXT("EnemyCount", "Enemies per wave"), S->EnemyCount, 0.25f, 3.f, 0.05f, EFormat::Percent);
	SliderRow(LOCTEXT("EnemySpeed", "Enemy speed"), S->EnemySpeed, 0.5f, 2.f, 0.05f, EFormat::Percent);
	SliderRow(LOCTEXT("WaveDelay", "Pause before each wave"), S->WaveDelay, 0.25f, 3.f, 0.05f, EFormat::Percent);
	SliderRow(LOCTEXT("HealWave", "Heal when a wave is cleared"), S->HealBetweenWaves, 0.f, 1.f, 0.01f, EFormat::Percent);
	Header(LOCTEXT("AssistHeader", "Assist"));
	SliderRow(LOCTEXT("AimAssist", "Aim assist"), S->AimAssist, 0.f, 1.f, 0.01f, EFormat::Percent);
	ToggleRow(LOCTEXT("DamageNumbers", "Damage numbers"), S->bShowDamageNumbers);
	ToggleRow(LOCTEXT("GodMode", "God mode (no damage)"), S->bGodMode);
	Info([]() { return LOCTEXT("TuningNote", "Enemy damage applies at once. Enemy health, count and speed apply to enemies that spawn from now on."); });

	// ---- Sound
	NewPage(LOCTEXT("SoundTab", "Sound"));
	Header(LOCTEXT("VolumeHeader", "Volume"));
	SliderRow(LOCTEXT("General", "General"), S->MasterVolume, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::Audio);
	SliderRow(LOCTEXT("Music", "Music"), S->MusicVolume, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::Audio);
	SliderRow(LOCTEXT("Sfx", "SFX (all effects)"), S->SfxVolume, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::None, static_cast<int32>(ESlasherSoundKind::Combat));
	SliderRow(LOCTEXT("Combat", "Combat (swings, hits)"), S->CombatVolume, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::None, static_cast<int32>(ESlasherSoundKind::Combat));
	SliderRow(LOCTEXT("Voices", "Voices (hurt, death)"), S->VoiceVolume, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::None, static_cast<int32>(ESlasherSoundKind::Voice));
	SliderRow(LOCTEXT("UiSound", "Menu clicks"), S->UiVolume, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::None, UiPreviewKind);
	Header(LOCTEXT("SoundBehaviorHeader", "Behavior"));
	SliderRow(LOCTEXT("PauseMusic", "Music while paused"), S->PauseMusicVolume, 0.f, 1.f, 0.01f, EFormat::Percent, EApply::Audio);
	ToggleRow(LOCTEXT("MuteUnfocused", "Mute when the window loses focus"), S->bMuteWhenUnfocused, EApply::Audio);

	// ---- Display (stored in the engine's own user settings)
	NewPage(LOCTEXT("DisplayTab", "Display"));
	Header(LOCTEXT("ScreenHeader", "Screen"));
	ChoiceRow(LOCTEXT("WindowMode", "Window mode"),
		{ LOCTEXT("Fullscreen", "Fullscreen"), LOCTEXT("Borderless", "Borderless"), LOCTEXT("Windowed", "Windowed") },
		[]() { const UGameUserSettings* G = GetDisplaySettings(); return G ? static_cast<float>(static_cast<int32>(G->GetFullscreenMode())) : 2.f; },
		[](float V) { if (UGameUserSettings* G = GetDisplaySettings()) { G->SetFullscreenMode(static_cast<EWindowMode::Type>(FMath::Clamp(FMath::RoundToInt(V), 0, 2))); } },
		EApply::Display);

	TArray<FText> ResolutionNames;
	for (const FIntPoint& R : Resolutions())
	{
		ResolutionNames.Add(FText::FromString(FString::Printf(TEXT("%d x %d"), R.X, R.Y)));
	}
	ChoiceRow(LOCTEXT("Resolution", "Resolution"), ResolutionNames,
		[]()
		{
			const UGameUserSettings* G = GetDisplaySettings();
			if (!G) { return 0.f; }
			const FIntPoint Current = G->GetScreenResolution();
			int32 Best = 0;
			int32 BestDist = MAX_int32;
			for (int32 i = 0; i < Resolutions().Num(); ++i)
			{
				const int32 Dist = FMath::Abs(Resolutions()[i].X - Current.X) + FMath::Abs(Resolutions()[i].Y - Current.Y);
				if (Dist < BestDist) { BestDist = Dist; Best = i; }
			}
			return static_cast<float>(Best);
		},
		[](float V) { if (UGameUserSettings* G = GetDisplaySettings()) { G->SetScreenResolution(Resolutions()[FMath::Clamp(FMath::RoundToInt(V), 0, Resolutions().Num() - 1)]); } },
		EApply::Display);

	{
		FOption O; O.Type = EType::Toggle; O.Label = LOCTEXT("VSync", "VSync");
		O.Get = []() { const UGameUserSettings* G = GetDisplaySettings(); return G && G->IsVSyncEnabled() ? 1.f : 0.f; };
		O.Set = [](float V) { if (UGameUserSettings* G = GetDisplaySettings()) { G->SetVSyncEnabled(V > 0.5f); } };
		O.Apply = EApply::Display;
		Push(MoveTemp(O));
	}

	TArray<FText> FpsNames;
	for (int32 Limit : FpsLimits())
	{
		FpsNames.Add(Limit == 0 ? LOCTEXT("Unlimited", "Unlimited") : FText::FromString(FString::Printf(TEXT("%d"), Limit)));
	}
	ChoiceRow(LOCTEXT("FpsLimit", "FPS limit"), FpsNames,
		[]()
		{
			const UGameUserSettings* G = GetDisplaySettings();
			const int32 Index = G ? FpsLimits().IndexOfByKey(FMath::RoundToInt(G->GetFrameRateLimit())) : 0;
			return static_cast<float>(Index == INDEX_NONE ? 0 : Index);
		},
		[](float V) { if (UGameUserSettings* G = GetDisplaySettings()) { G->SetFrameRateLimit(static_cast<float>(FpsLimits()[FMath::Clamp(FMath::RoundToInt(V), 0, FpsLimits().Num() - 1)])); } },
		EApply::Display);

	Header(LOCTEXT("QualityHeader", "Graphics"));
	ChoiceRow(LOCTEXT("Quality", "Quality preset"),
		{ LOCTEXT("QLow", "Low"), LOCTEXT("QMedium", "Medium"), LOCTEXT("QHigh", "High"), LOCTEXT("QEpic", "Epic") },
		[]() { const UGameUserSettings* G = GetDisplaySettings(); return G ? static_cast<float>(FMath::Clamp(G->GetOverallScalabilityLevel(), 0, 3)) : 3.f; },
		[](float V) { if (UGameUserSettings* G = GetDisplaySettings()) { G->SetOverallScalabilityLevel(FMath::Clamp(FMath::RoundToInt(V), 0, 3)); } },
		EApply::Display);
	Info([]() { return LOCTEXT("DisplayNote", "Display options are applied at once and saved when you leave this menu."); });

	// ---- Controls
	NewPage(LOCTEXT("ControlsTab", "Controls"));
	Info([]() { return LOCTEXT("ControlsNote", "Click a key, then press the new key or mouse button. Escape cancels. The arrow keys always move too, and Pause is always Tab."); });
	Header(LOCTEXT("MoveHeader", "Movement"));
	KeyRow(LOCTEXT("MoveUp", "Move up"), S->MoveUpKey);
	KeyRow(LOCTEXT("MoveDown", "Move down"), S->MoveDownKey);
	KeyRow(LOCTEXT("MoveLeft", "Move left"), S->MoveLeftKey);
	KeyRow(LOCTEXT("MoveRight", "Move right"), S->MoveRightKey);
	Header(LOCTEXT("ActionsHeader", "Actions"));
	KeyRow(LOCTEXT("Attack", "Attack"), S->AttackKey);
	KeyRow(LOCTEXT("Dash", "Dash"), S->DashKey);
	KeyRow(LOCTEXT("Roll", "Roll"), S->RollKey);
}

// ------------------------------------------------------------------ layout

bool USlasherSettingsWidget::Initialize()
{
	if (TitleMessage.IsEmpty())
	{
		TitleMessage = LOCTEXT("Title", "SETTINGS");
	}

	const bool bResult = Super::Initialize();
	if (bResult && WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return bResult;
}

void USlasherSettingsWidget::BuildDefaultLayout()
{
	Options.Reset();
	PageNames.Reset();
	OptionPage.Reset();
	TabButtons.Reset();
	Bindings.Reset();
	BuildOptions();

	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.82f));
	Dim->SetHorizontalAlignment(HAlign_Center);
	Dim->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Dim;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Dim->AddChild(Column);

	UTextBlock* Title = SlasherUI::MakeText(WidgetTree, TitleMessage, 48, FLinearColor(1.f, 0.92f, 0.7f));
	UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(Title);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));

	auto NewBinding = [this](int32 Index, USlasherOptionBinding::EKind Kind)
	{
		USlasherOptionBinding* B = NewObject<USlasherOptionBinding>(this);
		B->Index = Index;
		B->Kind = Kind;
		B->Owner = this;
		Bindings.Add(B);
		return B;
	};

	// ---- tab bar
	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (int32 i = 0; i < PageNames.Num(); ++i)
	{
		UTextBlock* Label = nullptr;
		UButton* Button = SlasherUI::MakeButton(WidgetTree, PageNames[i], Label);
		Label->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 24));
		Button->OnClicked.AddUniqueDynamic(NewBinding(i, USlasherOptionBinding::EKind::Tab), &USlasherOptionBinding::OnClick);
		TabButtons.Add(Button);

		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(165.f);
		Box->SetHeightOverride(48.f);
		Box->AddChild(Button);
		Tabs->AddChildToHorizontalBox(Box)->SetPadding(FMargin(4.f, 0.f));
	}
	UVerticalBoxSlot* TabsSlot = Column->AddChildToVerticalBox(Tabs);
	TabsSlot->SetHorizontalAlignment(HAlign_Center);
	TabsSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));

	// ---- pages (one scroll box each)
	TabSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	TArray<UScrollBox*> Pages;
	for (int32 i = 0; i < PageNames.Num(); ++i)
	{
		UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
		TabSwitcher->AddChild(Scroll);
		Pages.Add(Scroll);
	}
	USizeBox* SwitcherBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SwitcherBox->SetWidthOverride(860.f);
	SwitcherBox->SetHeightOverride(400.f);
	SwitcherBox->AddChild(TabSwitcher);
	Column->AddChildToVerticalBox(SwitcherBox)->SetHorizontalAlignment(HAlign_Center);

	for (int32 i = 0; i < Options.Num(); ++i)
	{
		FOption& O = Options[i];
		UScrollBox* Scroll = Pages[OptionPage[i]];

		if (O.Type == EType::Header)
		{
			UTextBlock* Text = SlasherUI::MakeText(WidgetTree, O.Label, 26, FLinearColor(1.f, 0.8f, 0.55f));
			Cast<UScrollBoxSlot>(Scroll->AddChild(Text))->SetPadding(FMargin(0.f, 14.f, 0.f, 4.f));
			continue;
		}
		if (O.Type == EType::Info)
		{
			UTextBlock* Text = SlasherUI::MakeText(WidgetTree, FText::GetEmpty(), 20, FLinearColor(1.f, 1.f, 1.f, 0.7f), false);
			Text->SetAutoWrapText(true);
			O.Value = Text;
			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			Box->SetWidthOverride(800.f);
			Box->AddChild(Text);
			Cast<UScrollBoxSlot>(Scroll->AddChild(Box))->SetPadding(FMargin(0.f, 6.f));
			continue;
		}

		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		LabelBox->SetWidthOverride(330.f);
		LabelBox->AddChild(SlasherUI::MakeText(WidgetTree, O.Label, 22, FLinearColor::White, false));
		Row->AddChildToHorizontalBox(LabelBox)->SetVerticalAlignment(VAlign_Center);

		USlasherOptionBinding* Binding = NewBinding(i, USlasherOptionBinding::EKind::Option);
		switch (O.Type)
		{
		case EType::Slider:
		{
			USizeBox* SliderBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			SliderBox->SetWidthOverride(340.f);
			SliderBox->SetHeightOverride(28.f);
			USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
			Slider->SetMinValue(O.Min);
			Slider->SetMaxValue(O.Max);
			Slider->SetStepSize(O.Step);
			Slider->OnValueChanged.AddUniqueDynamic(Binding, &USlasherOptionBinding::OnSlider);
			Slider->OnMouseCaptureEnd.AddUniqueDynamic(Binding, &USlasherOptionBinding::OnSliderEnd);
			SliderBox->AddChild(Slider);
			Row->AddChildToHorizontalBox(SliderBox)->SetVerticalAlignment(VAlign_Center);
			O.Slider = Slider;

			USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			ValueBox->SetWidthOverride(100.f);
			UTextBlock* Value = SlasherUI::MakeText(WidgetTree, FText::GetEmpty(), 22, FLinearColor::White, false);
			Value->SetJustification(ETextJustify::Right);
			ValueBox->AddChild(Value);
			UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueBox);
			ValueSlot->SetVerticalAlignment(VAlign_Center);
			ValueSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
			O.Value = Value;
			break;
		}
		case EType::Toggle:
		{
			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			Box->SetWidthOverride(34.f);
			Box->SetHeightOverride(34.f);
			UCheckBox* Check = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
			Check->OnCheckStateChanged.AddUniqueDynamic(Binding, &USlasherOptionBinding::OnCheck);
			Box->AddChild(Check);
			Row->AddChildToHorizontalBox(Box)->SetVerticalAlignment(VAlign_Center);
			O.Check = Check;
			break;
		}
		default:   // Choice and Key: one button
		{
			UTextBlock* Label = nullptr;
			UButton* Button = SlasherUI::MakeButton(WidgetTree, FText::GetEmpty(), Label);
			Label->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 20));
			Button->OnClicked.AddUniqueDynamic(Binding, &USlasherOptionBinding::OnClick);
			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			Box->SetWidthOverride(300.f);
			Box->SetHeightOverride(38.f);
			Box->AddChild(Button);
			Row->AddChildToHorizontalBox(Box)->SetVerticalAlignment(VAlign_Center);
			O.ButtonLabel = Label;
			break;
		}
		}
		Cast<UScrollBoxSlot>(Scroll->AddChild(Row))->SetPadding(FMargin(0.f, 5.f));
	}

	// ---- bottom buttons
	UHorizontalBox* Bottom = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	auto AddButton = [&](const FText& Text, TObjectPtr<UButton>& OutButton)
	{
		UTextBlock* Label = nullptr;
		OutButton = SlasherUI::MakeButton(WidgetTree, Text, Label);
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(260.f);
		Box->SetHeightOverride(56.f);
		Box->AddChild(OutButton);
		Bottom->AddChildToHorizontalBox(Box)->SetPadding(FMargin(10.f, 0.f));
	};
	AddButton(LOCTEXT("Reset", "Reset defaults"), ResetButton);
	AddButton(LOCTEXT("Back", "Back"), BackButton);
	UVerticalBoxSlot* BottomSlot = Column->AddChildToVerticalBox(Bottom);
	BottomSlot->SetHorizontalAlignment(HAlign_Center);
	BottomSlot->SetPadding(FMargin(0.f, 18.f, 0.f, 0.f));
}

void USlasherSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);

	if (ResetButton) { ResetButton->OnClicked.AddUniqueDynamic(this, &USlasherSettingsWidget::HandleReset); }
	if (BackButton)  { BackButton->OnClicked.AddUniqueDynamic(this, &USlasherSettingsWidget::HandleBack); }

	int32 StartPage = 0;
#if !UE_BUILD_SHIPPING
	FParse::Value(FCommandLine::Get(), TEXT("SlasherSettingsTab="), StartPage);
#endif
	SetPage(StartPage);
	RefreshFromSettings();
}

// ------------------------------------------------------------------ behavior

void USlasherSettingsWidget::SetPage(int32 Index)
{
	Index = FMath::Clamp(Index, 0, FMath::Max(PageNames.Num() - 1, 0));
	ListeningIndex = INDEX_NONE;
	if (TabSwitcher)
	{
		TabSwitcher->SetActiveWidgetIndex(Index);
	}
	const FLinearColor Normal(0.16f, 0.16f, 0.22f, 1.f);
	const FLinearColor Selected(0.85f, 0.6f, 0.12f, 1.f);
	for (int32 i = 0; i < TabButtons.Num(); ++i)
	{
		if (UButton* B = TabButtons[i].Get())
		{
			B->SetBackgroundColor(i == Index ? Selected : Normal);
		}
	}
	RefreshFromSettings();
}

void USlasherSettingsWidget::RefreshFromSettings()
{
	for (int32 i = 0; i < Options.Num(); ++i)
	{
		FOption& O = Options[i];
		switch (O.Type)
		{
		case EType::Slider:
		{
			const float V = O.Get();
			if (USlider* Slider = O.Slider.Get()) { Slider->SetValue(V); }
			if (UTextBlock* Text = O.Value.Get())
			{
				switch (O.Format)
				{
				case EFormat::Integer: Text->SetText(FText::FromString(FString::Printf(TEXT("%d"), FMath::RoundToInt(V)))); break;
				case EFormat::Pixels:  Text->SetText(FText::FromString(FString::Printf(TEXT("%.1f px"), V))); break;
				default:               Text->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(V * 100.f)))); break;
				}
			}
			break;
		}
		case EType::Toggle:
			if (UCheckBox* Check = O.Check.Get()) { Check->SetIsChecked(O.Get() > 0.5f); }
			break;
		case EType::Choice:
			if (UTextBlock* Label = O.ButtonLabel.Get())
			{
				const int32 Index = FMath::Clamp(FMath::RoundToInt(O.Get()), 0, FMath::Max(O.Choices.Num() - 1, 0));
				Label->SetText(O.Choices.IsValidIndex(Index) ? O.Choices[Index] : FText::GetEmpty());
			}
			break;
		case EType::Key:
			if (UTextBlock* Label = O.ButtonLabel.Get())
			{
				Label->SetText(ListeningIndex == i ? LOCTEXT("PressKey", "Press a key...") : O.KeyPtr->GetDisplayName());
			}
			break;
		case EType::Info:
			if (UTextBlock* Text = O.Value.Get()) { Text->SetText(O.Text()); }
			break;
		default:
			break;
		}
	}
}

void USlasherSettingsWidget::ApplyOption(EApply Apply)
{
	switch (Apply)
	{
	case EApply::Hero:
		if (ASlasherHero* Hero = Cast<ASlasherHero>(GetOwningPlayerPawn()))
		{
			Hero->ApplyVisualSettings();
		}
		break;
	case EApply::Audio:
		if (ASlasherPlayerController* PC = Cast<ASlasherPlayerController>(GetOwningPlayer()))
		{
			PC->ApplyAudioSettings();
		}
		break;
	case EApply::Display:
		if (UGameUserSettings* G = GetDisplaySettings())
		{
			G->ApplySettings(false);
		}
		break;
	default:
		break;
	}
}

void USlasherSettingsWidget::HandleOptionValue(int32 Index, float Value)
{
	if (!Options.IsValidIndex(Index) || !Options[Index].Set)
	{
		return;
	}
	Options[Index].Set(Value);
	ApplyOption(Options[Index].Apply);
	RefreshFromSettings();
}

void USlasherSettingsWidget::HandleOptionClick(int32 Index)
{
	if (!Options.IsValidIndex(Index))
	{
		return;
	}
	FOption& O = Options[Index];
	if (O.Type == EType::Key)
	{
		ListeningIndex = (ListeningIndex == Index) ? INDEX_NONE : Index;
		RefreshFromSettings();
	}
	else if (O.Type == EType::Choice && O.Choices.Num() > 0)
	{
		const int32 Next = (FMath::RoundToInt(O.Get()) + 1) % O.Choices.Num();
		HandleOptionValue(Index, static_cast<float>(Next));
	}
}

void USlasherSettingsWidget::HandleOptionSliderEnd(int32 Index)
{
	// Sound sliders play a sample so the level can be judged.
	if (Options.IsValidIndex(Index) && Options[Index].PreviewKind == UiPreviewKind)
	{
		SlasherUI::PlayClick(GetOwningPlayer());
	}
	else if (Options.IsValidIndex(Index) && Options[Index].PreviewKind >= 0)
	{
		if (ASlasherHero* Hero = Cast<ASlasherHero>(GetOwningPlayerPawn()))
		{
			Hero->PlaySoundPreview(static_cast<ESlasherSoundKind>(Options[Index].PreviewKind));
		}
	}
}

void USlasherSettingsWidget::HandleReset()
{
	USlasherVisualSettings::Get()->ResetToDefaults();
	ListeningIndex = INDEX_NONE;
	RefreshFromSettings();
	ApplyOption(EApply::Hero);
	ApplyOption(EApply::Audio);
}

void USlasherSettingsWidget::SaveAndClose()
{
	USlasherVisualSettings::Get()->Save();
	if (UGameUserSettings* G = GetDisplaySettings())
	{
		G->SaveSettings();
	}
	if (ASlasherPlayerController* PC = Cast<ASlasherPlayerController>(GetOwningPlayer()))
	{
		PC->CloseSettings();
	}
}

void USlasherSettingsWidget::HandleBack()
{
	SaveAndClose();
}

FReply USlasherSettingsWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	if (ListeningIndex != INDEX_NONE)
	{
		if (!InKeyEvent.IsRepeat())
		{
			if (Key != EKeys::Escape && !Key.IsGamepadKey() && Options.IsValidIndex(ListeningIndex) && Options[ListeningIndex].KeyPtr)
			{
				*Options[ListeningIndex].KeyPtr = Key;
			}
			ListeningIndex = INDEX_NONE;
			RefreshFromSettings();
		}
		return FReply::Handled();
	}

	if ((Key == EKeys::Tab || Key == EKeys::Escape) && !InKeyEvent.IsRepeat())
	{
		SaveAndClose();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply USlasherSettingsWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (ListeningIndex != INDEX_NONE)
	{
		if (Options.IsValidIndex(ListeningIndex) && Options[ListeningIndex].KeyPtr)
		{
			*Options[ListeningIndex].KeyPtr = InMouseEvent.GetEffectingButton();
		}
		ListeningIndex = INDEX_NONE;
		RefreshFromSettings();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

#undef LOCTEXT_NAMESPACE
