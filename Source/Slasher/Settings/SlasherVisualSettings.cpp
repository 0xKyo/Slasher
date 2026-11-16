#include "SlasherVisualSettings.h"

void USlasherVisualSettings::ResetToDefaults()
{
	// Visual
	VignetteStrength = 0.6f;
	VignetteSize = 0.45f;
	VignetteSoftness = 0.5f;
	bShowBlood = true;
	BloodAmount = 1.f;
	bShowWeaponTrail = true;
	OutlineThickness = 1.2f;
	ColorBands = 4.f;
	Saturation = 1.25f;
	UnderworldTint = 1.f;
	Brightness = 1.f;
	Contrast = 1.f;
	CameraZoom = 1.f;
	bShowControlsHint = true;
	bShowEnemyCounter = true;

	// Gameplay
	Difficulty = ESlasherDifficulty::Normal;
	CustomHeroHealth = 1.f;
	CustomEnemyHealth = 1.f;
	CustomEnemyDamage = 1.f;
	HeroDamage = 1.f;
	EnemyCount = 1.f;
	EnemySpeed = 1.f;
	WaveDelay = 1.f;
	HealBetweenWaves = 0.f;
	AimAssist = 0.f;
	bShowDamageNumbers = true;
	bGodMode = false;

	// Sound
	MasterVolume = 1.f;
	MusicVolume = 1.f;
	SfxVolume = 1.f;
	CombatVolume = 1.f;
	VoiceVolume = 1.f;
	UiVolume = 1.f;
	PauseMusicVolume = 0.6f;
	bMuteWhenUnfocused = true;

	// Controls
	MoveUpKey = EKeys::W;
	MoveDownKey = EKeys::S;
	MoveLeftKey = EKeys::A;
	MoveRightKey = EKeys::D;
	AttackKey = EKeys::LeftMouseButton;
	DashKey = EKeys::SpaceBar;
	RollKey = EKeys::RightMouseButton;
}

float USlasherVisualSettings::GetHeroHealthMultiplier() const
{
	switch (Difficulty)
	{
	case ESlasherDifficulty::Easy: return EasyHeroHealth;
	case ESlasherDifficulty::Hard: return HardHeroHealth;
	case ESlasherDifficulty::Custom: return CustomHeroHealth;
	default: return 1.f;
	}
}

float USlasherVisualSettings::GetEnemyHealthMultiplier() const
{
	switch (Difficulty)
	{
	case ESlasherDifficulty::Easy: return EasyEnemyHealth;
	case ESlasherDifficulty::Hard: return HardEnemyHealth;
	case ESlasherDifficulty::Custom: return CustomEnemyHealth;
	default: return 1.f;
	}
}

float USlasherVisualSettings::GetEnemyDamageMultiplier() const
{
	switch (Difficulty)
	{
	case ESlasherDifficulty::Easy: return EasyEnemyDamage;
	case ESlasherDifficulty::Hard: return HardEnemyDamage;
	case ESlasherDifficulty::Custom: return CustomEnemyDamage;
	default: return 1.f;
	}
}
