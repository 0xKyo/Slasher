// Slasher - base class shared by the hero and the enemies.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SlasherVisualSettings.h"
#include "SlasherCharacterBase.generated.h"

class UAnimSequence;
class USoundBase;
class UNiagaraSystem;
class UNiagaraComponent;
class UStaticMeshComponent;
class ASlasherCharacterBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSlasherHealthChanged, float, Health, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSlasherDied, ASlasherCharacterBase*, Character);

/**
 * Health, damage, hit reactions, death, blood, sounds and the single-node animation
 * handling shared by every combatant. Everything tunable is exposed so the Blueprint
 * children (BP_SlasherHero, BP_Orc_*) can change it without touching C++.
 */
UCLASS(Abstract)
class SLASHER_API ASlasherCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	ASlasherCharacterBase();

	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Slasher|Combat")
	bool IsDead() const { return bDead; }

	UFUNCTION(BlueprintPure, Category = "Slasher|Combat")
	bool IsAttacking() const { return bAttacking; }

	UFUNCTION(BlueprintPure, Category = "Slasher|Combat")
	bool IsStaggered() const;

	UFUNCTION(BlueprintPure, Category = "Slasher|Combat")
	float GetHealthFraction() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	UFUNCTION(BlueprintCallable, Category = "Slasher|Combat")
	void SetHealth(float NewHealth);

	UFUNCTION(BlueprintCallable, Category = "Slasher|Combat")
	void Heal(float Amount);

	UPROPERTY(BlueprintAssignable, Category = "Slasher|Combat")
	FSlasherHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Slasher|Combat")
	FSlasherDied OnDied;

	/** Blueprint hooks for extra feedback (camera shake, flashes, ...). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Slasher|Combat")
	void ReceiveDamaged(float Damage, float NewHealth);

	UFUNCTION(BlueprintImplementableEvent, Category = "Slasher|Combat")
	void ReceiveDied();

	// ---------------------------------------------------------------- Stats
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Stats", meta = (ClampMin = "1"))
	float MaxHealth = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Slasher|Stats")
	float Health = 100.f;

	/** Extra scales applied when the character appears (the room sets them per wave). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Stats", meta = (ExposeOnSpawn = "true"))
	float HealthScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Stats", meta = (ExposeOnSpawn = "true"))
	float DamageScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Stats", meta = (ExposeOnSpawn = "true"))
	float SpeedScale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Stats")
	float MoveSpeed = 450.f;

	/** True for the hero, false for enemies. Melee attacks only hurt the other team. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slasher|Stats")
	bool bIsPlayerTeam = false;

	// ---------------------------------------------------------------- Melee
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat")
	float AttackDamage = 20.f;

	/** Distance in front of the character where the hit sphere is centered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat")
	float AttackRange = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat")
	float AttackRadius = 130.f;

	/** Moment of the swing (0..1 of the animation) where damage is applied. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat", meta = (ClampMin = "0", ClampMax = "1"))
	float AttackHitFraction = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat")
	float AttackKnockback = 500.f;

	/** Probability (0..1) that a received hit interrupts the character with the hit animation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat", meta = (ClampMin = "0", ClampMax = "1"))
	float StaggerChance = 1.f;

	/** Scales the knockback received (0 = immovable, like the boss). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat")
	float KnockbackMultiplier = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat")
	float HitAnimPlayRate = 1.f;

	/** Seconds the body stays after dying (<= 0 keeps it forever). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Combat")
	float CorpseLifetime = 6.f;

	// ---------------------------------------------------------------- Animations
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Animation")
	TObjectPtr<UAnimSequence> IdleAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Animation")
	TObjectPtr<UAnimSequence> MoveAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Animation")
	TObjectPtr<UAnimSequence> HitAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Animation")
	TObjectPtr<UAnimSequence> DeathAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Animation")
	TArray<TObjectPtr<UAnimSequence>> AttackAnims;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Animation")
	float AttackPlayRate = 1.f;

	/** Minimum horizontal speed that switches idle -> move animation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Animation")
	float MoveAnimSpeedThreshold = 40.f;

	// ---------------------------------------------------------------- Audio
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Audio")
	TArray<TObjectPtr<USoundBase>> SwingSounds;

	/** Played at the victim when one of our attacks connects. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Audio")
	TArray<TObjectPtr<USoundBase>> ImpactSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Audio")
	TArray<TObjectPtr<USoundBase>> HurtSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Audio")
	TArray<TObjectPtr<USoundBase>> DeathSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Audio")
	float SoundVolume = 1.f;

	// ---------------------------------------------------------------- Blood
	/** Splat left on the floor when this character is hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Blood")
	TObjectPtr<UNiagaraSystem> HitBloodFX;

	/** Bigger pool when this character dies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Blood")
	TObjectPtr<UNiagaraSystem> DeathBloodFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Blood")
	float BloodScale = 1.f;

	// ---------------------------------------------------------------- Damage numbers
	/** Floating number spawned when this character is hurt (needs the "Show damage numbers" option). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Feedback")
	TSubclassOf<class ASlasherDamageNumber> DamageNumberClass;

	// ---------------------------------------------------------------- Equipment
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slasher|Equipment")
	TObjectPtr<UStaticMeshComponent> Weapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slasher|Equipment")
	TObjectPtr<UStaticMeshComponent> Offhand;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Equipment")
	FName WeaponSocketName = TEXT("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Equipment")
	FName OffhandSocketName = TEXT("hand_l");

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Plays an animation once (or looped) and returns its duration in seconds at the given rate. */
	float PlayAnim(UAnimSequence* Anim, float PlayRate = 1.f, bool bLoop = false);

	/** Starts an attack: animation + a timed hit + a timed end. Returns false if it cannot start. */
	bool BeginAttack(UAnimSequence* Anim, float PlayRate, float HitFraction, float Damage, float Range, float Radius, float Knockback);

	void CancelAttack();

	/** Damage frame of the current attack. */
	virtual void OnAttackHitFrame();

	/** Called when the attack animation ends (not when it is cancelled). */
	virtual void OnAttackFinished();

	virtual void Die();

	/** Sphere test in front of the character; damages every living enemy of the other team. */
	int32 ApplyMeleeDamage(float Damage, float Range, float Radius, float Knockback);

	void PlayRandomSound(const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location, ESlasherSoundKind Kind = ESlasherSoundKind::Combat) const;
	void SpawnFloorBlood(UNiagaraSystem* System, const FVector& Direction) const;

	bool bDead = false;
	bool bAttacking = false;

	/** World time until which a one-shot animation owns the mesh. */
	float BusyUntil = 0.f;
	float StaggerUntil = 0.f;

private:
	void UpdateLocomotionAnim();
	void HitFrameTimerCallback();
	void AttackEndTimerCallback();
	void ApplyKnockback(const FVector& Direction, float Strength);

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> CurrentLoopAnim;

	FTimerHandle HitFrameTimer;
	FTimerHandle AttackEndTimer;

	float CurrentDamage = 0.f;
	float CurrentRange = 0.f;
	float CurrentRadius = 0.f;
	float CurrentKnockback = 0.f;
};
