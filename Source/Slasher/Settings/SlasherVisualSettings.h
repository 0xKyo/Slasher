// Slasher - player editable options (visual, gameplay, sound, controls), saved to GameUserSettings.ini.
// Display options (resolution, window mode, VSync, FPS limit, quality) live in UGameUserSettings itself.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UObject/Object.h"
#include "SlasherVisualSettings.generated.h"

UENUM(BlueprintType)
enum class ESlasherDifficulty : uint8
{
	Easy,
	Normal,
	Hard,
	Custom
};

/** Which sound slider a sound belongs to. */
UENUM(BlueprintType)
enum class ESlasherSoundKind : uint8
{
	Combat,   // swings, impacts, dash
	Voice     // hurt and death cries
};

UCLASS(Config = GameUserSettings)
class SLASHER_API USlasherVisualSettings : public UObject
{
	GENERATED_BODY()

public:
	// ---------------------------------------------------------------- Visual
	/** Vignette: 0 = off, 1 = strongest blur on the borders of the screen. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0", ClampMax = "1"))
	float VignetteStrength = 0.6f;

	/** Size of the sharp area around the character (0 = tiny, 1 = almost the whole screen). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0", ClampMax = "1"))
	float VignetteSize = 0.45f;

	/** How gradual the transition from sharp to blurred is (0 = abrupt, 1 = very smooth). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Vignette", meta = (ClampMin = "0", ClampMax = "1"))
	float VignetteSoftness = 0.5f;

	/** Shows blood splats on the floor. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Blood")
	bool bShowBlood = true;

	/** Size of the blood splats (1 = the size set in each character Blueprint). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Blood", meta = (ClampMin = "0", ClampMax = "2"))
	float BloodAmount = 1.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Effects")
	bool bShowWeaponTrail = true;

	/** Cell-shading outline thickness in pixels. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Cell Shading", meta = (ClampMin = "0", ClampMax = "3"))
	float OutlineThickness = 1.2f;

	/** Number of light steps of the cell-shading. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Cell Shading", meta = (ClampMin = "2", ClampMax = "8"))
	float ColorBands = 4.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Cell Shading", meta = (ClampMin = "0.5", ClampMax = "2"))
	float Saturation = 1.25f;

	/** Strength of the red underworld tint (0 = neutral colors). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Cell Shading", meta = (ClampMin = "0", ClampMax = "1"))
	float UnderworldTint = 1.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Image", meta = (ClampMin = "0.5", ClampMax = "1.5"))
	float Brightness = 1.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Image", meta = (ClampMin = "0.5", ClampMax = "1.5"))
	float Contrast = 1.f;

	/** Camera distance multiplier (smaller = closer). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Camera", meta = (ClampMin = "0.6", ClampMax = "1.5"))
	float CameraZoom = 1.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bShowControlsHint = true;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "HUD")
	bool bShowEnemyCounter = true;

	// ---------------------------------------------------------------- Gameplay
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay")
	ESlasherDifficulty Difficulty = ESlasherDifficulty::Normal;

	/** Multipliers per difficulty (Normal is always 1). */
	UPROPERTY(Config, EditAnywhere, Category = "Gameplay|Easy")
	float EasyHeroHealth = 1.5f;
	UPROPERTY(Config, EditAnywhere, Category = "Gameplay|Easy")
	float EasyEnemyHealth = 0.7f;
	UPROPERTY(Config, EditAnywhere, Category = "Gameplay|Easy")
	float EasyEnemyDamage = 0.75f;

	UPROPERTY(Config, EditAnywhere, Category = "Gameplay|Hard")
	float HardHeroHealth = 1.0f;
	UPROPERTY(Config, EditAnywhere, Category = "Gameplay|Hard")
	float HardEnemyHealth = 1.6f;
	UPROPERTY(Config, EditAnywhere, Category = "Gameplay|Hard")
	float HardEnemyDamage = 1.4f;

	/** Multipliers used when Difficulty is Custom. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Custom", meta = (ClampMin = "0.25", ClampMax = "3"))
	float CustomHeroHealth = 1.f;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Custom", meta = (ClampMin = "0.25", ClampMax = "3"))
	float CustomEnemyHealth = 1.f;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Custom", meta = (ClampMin = "0.25", ClampMax = "3"))
	float CustomEnemyDamage = 1.f;

	/** Always applied, on top of the difficulty. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Tuning", meta = (ClampMin = "0.25", ClampMax = "4"))
	float HeroDamage = 1.f;

	/** Multiplies how many enemies each wave spawns (bosses are not multiplied). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Tuning", meta = (ClampMin = "0.25", ClampMax = "3"))
	float EnemyCount = 1.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Tuning", meta = (ClampMin = "0.5", ClampMax = "2"))
	float EnemySpeed = 1.f;

	/** Multiplies the pause before each wave. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Tuning", meta = (ClampMin = "0.25", ClampMax = "3"))
	float WaveDelay = 1.f;

	/** Fraction of max health restored every time a wave is cleared. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Tuning", meta = (ClampMin = "0", ClampMax = "1"))
	float HealBetweenWaves = 0.f;

	/** How far from the cursor an enemy can be and still be targeted by your attacks (0 = off). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Assist", meta = (ClampMin = "0", ClampMax = "1"))
	float AimAssist = 0.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Assist")
	bool bShowDamageNumbers = true;

	/** The hero takes no damage (useful to polish the room). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Gameplay|Assist")
	bool bGodMode = false;

	// ---------------------------------------------------------------- Sound
	/** General volume: scales both music and effects. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float MasterVolume = 1.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float MusicVolume = 1.f;

	/** All sound effects. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float SfxVolume = 1.f;

	/** Swings, impacts and dashes (on top of SFX). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float CombatVolume = 1.f;

	/** Hurt and death cries (on top of SFX). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float VoiceVolume = 1.f;

	/** Menu click sounds. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float UiVolume = 1.f;

	/** Music level while the pause menu is open (1 = no change). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound", meta = (ClampMin = "0", ClampMax = "1"))
	float PauseMusicVolume = 0.6f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Sound")
	bool bMuteWhenUnfocused = true;

	// ---------------------------------------------------------------- Controls (Pause stays on Tab)
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Controls")
	FKey MoveUpKey = EKeys::W;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Controls")
	FKey MoveDownKey = EKeys::S;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Controls")
	FKey MoveLeftKey = EKeys::A;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Controls")
	FKey MoveRightKey = EKeys::D;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Controls")
	FKey AttackKey = EKeys::LeftMouseButton;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Controls")
	FKey DashKey = EKeys::SpaceBar;
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Controls")
	FKey RollKey = EKeys::RightMouseButton;

	float GetHeroHealthMultiplier() const;
	float GetEnemyHealthMultiplier() const;
	float GetEnemyDamageMultiplier() const;

	float GetMusicGain() const { return MasterVolume * MusicVolume; }
	float GetSfxGain() const { return MasterVolume * SfxVolume; }
	float GetUiGain() const { return MasterVolume * UiVolume; }
	float GetSfxGain(ESlasherSoundKind Kind) const { return GetSfxGain() * (Kind == ESlasherSoundKind::Combat ? CombatVolume : VoiceVolume); }

	static USlasherVisualSettings* Get() { return GetMutableDefault<USlasherVisualSettings>(); }

	/** Puts every option back to its default (display options included). */
	void ResetToDefaults();
	void Save() { SaveConfig(); }
};
