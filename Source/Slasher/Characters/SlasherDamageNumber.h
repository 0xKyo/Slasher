// Slasher - floating damage number: rises, faces the camera and fades out.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SlasherDamageNumber.generated.h"

class UTextRenderComponent;

UCLASS(Blueprintable)
class SLASHER_API ASlasherDamageNumber : public AActor
{
	GENERATED_BODY()

public:
	ASlasherDamageNumber();

	virtual void Tick(float DeltaSeconds) override;

	void SetAmount(float Amount, bool bAgainstHero);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Slasher|DamageNumber")
	TObjectPtr<UTextRenderComponent> Text;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|DamageNumber")
	float Lifetime = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|DamageNumber")
	float RiseSpeed = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|DamageNumber")
	float TextSize = 46.f;

	/** Color when an enemy is hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|DamageNumber")
	FColor EnemyHitColor = FColor(255, 224, 120);

	/** Color when the hero is hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slasher|DamageNumber")
	FColor HeroHitColor = FColor(255, 70, 70);

private:
	float Age = 0.f;
	FColor BaseColor = FColor::White;
};
