#include "SlasherEnemy.h"

#include "AIController.h"
#include "Animation/AnimSequence.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "SlasherHero.h"

ASlasherEnemy::ASlasherEnemy()
{
	bIsPlayerTeam = false;
	MaxHealth = 60.f;
	MoveSpeed = 320.f;
	AttackDamage = 12.f;
	AttackRange = 110.f;
	AttackRadius = 110.f;
	AttackHitFraction = 0.5f;
	AttackKnockback = 250.f;
	StaggerChance = 1.f;

	// Without a controller CharacterMovement ignores AddMovementInput, so enemies get a plain AIController.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
}

void ASlasherEnemy::BeginPlay()
{
	Super::BeginPlay();

	const float Now = GetWorld()->GetTimeSeconds();
	ActiveFromTime = Now + SpawnDelay;
	NextAttackTime = ActiveFromTime + FMath::FRandRange(0.f, AttackCooldownJitter);
	NextSpecialTime = ActiveFromTime + SpecialInterval;
}

void ASlasherEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDead || bAttacking || IsStaggered())
	{
		return;
	}

	UWorld* World = GetWorld();
	const float Now = World->GetTimeSeconds();
	if (Now < ActiveFromTime)
	{
		return;
	}

	if (!Target)
	{
		Target = Cast<ASlasherHero>(UGameplayStatics::GetPlayerPawn(this, 0));
	}
	if (!Target || Target->IsDead())
	{
		return;
	}

	FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	ToTarget.Z = 0.f;
	const float Distance = ToTarget.Size();
	const FVector Direction = ToTarget.GetSafeNormal();

	// Turn toward the hero.
	if (!Direction.IsNearlyZero())
	{
		const FRotator Wanted(0.f, Direction.Rotation().Yaw, 0.f);
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Wanted, DeltaSeconds, TurnSpeed));
	}

	if (SpecialInterval > 0.f && SpecialAnim && Now >= NextSpecialTime && Distance <= SpecialTriggerDistance)
	{
		StartSpecialAttack();
		return;
	}

	if (Distance <= AttackStartDistance)
	{
		if (Now >= NextAttackTime)
		{
			StartNormalAttack();
		}
		return;
	}

	AddMovementInput(Direction, 1.f);
}

void ASlasherEnemy::StartNormalAttack()
{
	if (AttackAnims.Num() == 0)
	{
		return;
	}
	UAnimSequence* Anim = AttackAnims[FMath::RandRange(0, AttackAnims.Num() - 1)];
	BeginAttack(Anim, AttackPlayRate, AttackHitFraction, AttackDamage, AttackRange, AttackRadius, AttackKnockback);
}

void ASlasherEnemy::StartSpecialAttack()
{
	// The slam is centered on the boss itself (range 0) and hits everything around it.
	BeginAttack(SpecialAnim, SpecialPlayRate, AttackHitFraction, SpecialDamage, 0.f, SpecialRadius, SpecialKnockback);
	NextSpecialTime = GetWorld()->GetTimeSeconds() + SpecialInterval;
}

void ASlasherEnemy::OnAttackFinished()
{
	BusyUntil = GetWorld()->GetTimeSeconds();
	NextAttackTime = GetWorld()->GetTimeSeconds() + AttackCooldown + FMath::FRandRange(0.f, AttackCooldownJitter);
}
