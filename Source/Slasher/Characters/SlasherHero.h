// Slasher - the player character: WASD movement, mouse aiming, combo attack and dash.

#pragma once

#include "CoreMinimal.h"
#include "SlasherCharacterBase.h"
#include "SlasherHero.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UNiagaraComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS(Blueprintable)
class SLASHER_API ASlasherHero : public ASlasherCharacterBase
{
	GENERATED_BODY()

public:
	ASlasherHero();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Slasher|Hero")
	bool IsDashing() const { return bDashing; }

	// ---------------------------------------------------------------- Camera
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slasher|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slasher|Camera")
	TObjectPtr<UCameraComponent> Camera;

	/** Fixed camera pitch. -45 gives the classic 45 degree isometric view. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Camera")
	float CameraPitch = -45.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Camera")
	float CameraYaw = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Camera")
	float CameraDistance = 1500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Camera")
	float CameraFieldOfView = 45.f;

	/** Post process material added to the camera (the cell-shading effect). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Camera")
	TObjectPtr<UMaterialInterface> CellShadeMaterial;

	/** Post process material with the blurred borders (the Vignette effect). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Camera")
	TObjectPtr<UMaterialInterface> VignetteMaterial;

	/** Blur radius in pixels reached with Vignette Strength = 100%. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Camera")
	float VignetteMaxBlurPixels = 22.f;

	/** Plays a sample of a sound category (used by the sound sliders in Settings). */
	UFUNCTION(BlueprintCallable, Category = "Slasher|Hero")
	void PlaySoundPreview(ESlasherSoundKind Kind);

	/** Pushes the player's visual settings (vignette, cell-shading, image, zoom) into the camera. */
	UFUNCTION(BlueprintCallable, Category = "Slasher|Camera")
	void ApplyVisualSettings();

	// ---------------------------------------------------------------- Weapon FX
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slasher|Equipment")
	TObjectPtr<UNiagaraComponent> WeaponTrail;

	// ---------------------------------------------------------------- Attack
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Attack")
	float AttackLungeSpeed = 450.f;

	/** Damage multiplier added per combo step (0.2 = +20% each hit of the chain). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Attack")
	float ComboDamageBonus = 0.2f;

	/** Seconds after the last swing before the combo goes back to the first hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Attack")
	float ComboResetTime = 0.7f;

	// ---------------------------------------------------------------- Dash
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Dash")
	TObjectPtr<UAnimSequence> DashAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Dash")
	float DashSpeed = 1800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Dash")
	float DashDuration = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Dash")
	float DashCooldown = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Dash")
	TArray<TObjectPtr<USoundBase>> DashSounds;

	// ---------------------------------------------------------------- Roll (right mouse button)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Roll")
	TObjectPtr<UAnimSequence> RollAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Roll")
	float RollSpeed = 1250.f;

	/** Seconds of movement and invulnerability. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Roll")
	float RollDuration = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Roll")
	float RollCooldown = 0.9f;

	/** Degrees per second the roll can turn toward the direction you hold (0 = fixed direction). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Hero|Roll")
	float RollSteerRate = 540.f;

protected:
	virtual void BeginPlay() override;
	virtual void OnAttackFinished() override;
	virtual void OnAttackHitFrame() override;
	virtual void Die() override;

private:
	FVector ReadMoveInput() const;
	bool GetCursorGroundPoint(FVector& OutPoint) const;
	void FaceDirection(const FVector& Direction, float DeltaSeconds, float InterpSpeed);
	void FaceCursorInstant();
	void StartAttack();
	void StartDash(const FVector& Direction);
	void StartRoll(const FVector& Direction);
	void StartEvade(const FVector& Direction, UAnimSequence* Anim, float Speed, float Duration, float Cooldown, float SteerRate);
	void EndDash();
	void SetTrailActive(bool bActive);

	bool bDashing = false;
	bool bInvulnerable = false;
	bool bAttackBuffered = false;
	int32 ComboIndex = 0;
	float LastAttackEndTime = -100.f;
	float NextDashTime = 0.f;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> VignetteMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CellShadeMID;

	FTimerHandle DashTimer;
	FVector EvadeDirection = FVector::ForwardVector;
	float EvadeSpeed = 0.f;
	float EvadeSteerRate = 0.f;
	float SavedMaxAcceleration = 0.f;
};
