// Slasher - melee enemy. Light orc, heavy orc and boss are Blueprint children with different numbers.

#pragma once

#include "CoreMinimal.h"
#include "SlasherCharacterBase.h"
#include "SlasherEnemy.generated.h"

class ASlasherHero;

UCLASS(Blueprintable)
class SLASHER_API ASlasherEnemy : public ASlasherCharacterBase
{
	GENERATED_BODY()

public:
	ASlasherEnemy();

	virtual void Tick(float DeltaSeconds) override;

	/** Shown in the HUD boss bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy")
	bool bIsBoss = false;

	/** The enemy starts a swing when the hero is closer than this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy")
	float AttackStartDistance = 170.f;

	/** Seconds between two normal attacks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy")
	float AttackCooldown = 1.6f;

	/** Random extra delay so a group does not strike in sync. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy")
	float AttackCooldownJitter = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy")
	float TurnSpeed = 540.f;

	/** Waiting time after spawning before the enemy starts moving. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy")
	float SpawnDelay = 0.6f;

	// ---------------------------------------------------------------- Special attack (area slam)
	/** Seconds between special attacks. 0 disables it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy|Special")
	float SpecialInterval = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy|Special")
	TObjectPtr<UAnimSequence> SpecialAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy|Special")
	float SpecialDamage = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy|Special")
	float SpecialRadius = 420.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy|Special")
	float SpecialKnockback = 900.f;

	/** The slam is used only when the hero is closer than this. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy|Special")
	float SpecialTriggerDistance = 380.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|Enemy|Special")
	float SpecialPlayRate = 0.8f;

protected:
	virtual void BeginPlay() override;
	virtual void OnAttackFinished() override;

private:
	void StartNormalAttack();
	void StartSpecialAttack();

	UPROPERTY(Transient)
	TObjectPtr<ASlasherHero> Target;

	float NextAttackTime = 0.f;
	float NextSpecialTime = 0.f;
	float ActiveFromTime = 0.f;
};
