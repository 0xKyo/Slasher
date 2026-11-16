#include "SlasherCharacterBase.h"

#include "Animation/AnimSequence.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "SlasherDamageNumber.h"
#include "SlasherVisualSettings.h"
#include "TimerManager.h"

ASlasherCharacterBase::ASlasherCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 90.f);

	// The Polyart / orc skeletons face +Y, so the mesh is turned to face the actor's +X.
	GetMesh()->SetRelativeLocation(FVector(0.f, 0.f, -90.f));
	GetMesh()->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = false;
	Move->bUseControllerDesiredRotation = false;
	Move->RotationRate = FRotator(0.f, 720.f, 0.f);
	Move->MaxWalkSpeed = MoveSpeed;
	Move->BrakingDecelerationWalking = 2400.f;
	Move->GroundFriction = 12.f;
	Move->bConstrainToPlane = false;

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	Weapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Weapon"));
	Weapon->SetupAttachment(GetMesh(), WeaponSocketName);
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Weapon->SetGenerateOverlapEvents(false);
	Weapon->SetCastShadow(true);

	Offhand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Offhand"));
	Offhand->SetupAttachment(GetMesh(), OffhandSocketName);
	Offhand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Offhand->SetGenerateOverlapEvents(false);
}

void ASlasherCharacterBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// Sockets are editable per Blueprint, so re-attach with the configured names.
	const FAttachmentTransformRules Rules(EAttachmentRule::KeepRelative, false);
	if (Weapon && GetMesh())
	{
		Weapon->AttachToComponent(GetMesh(), Rules, WeaponSocketName);
	}
	if (Offhand && GetMesh())
	{
		Offhand->AttachToComponent(GetMesh(), Rules, OffhandSocketName);
	}
}

void ASlasherCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// Difficulty scales health when the character appears.
	const USlasherVisualSettings* Settings = USlasherVisualSettings::Get();
	MaxHealth *= bIsPlayerTeam ? Settings->GetHeroHealthMultiplier() : Settings->GetEnemyHealthMultiplier();
	MaxHealth *= HealthScale;
	Health = MaxHealth;
	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed * SpeedScale;

	if (IdleAnim)
	{
		CurrentLoopAnim = IdleAnim;
		GetMesh()->PlayAnimation(IdleAnim, true);
	}
}

void ASlasherCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateLocomotionAnim();
}

bool ASlasherCharacterBase::IsStaggered() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < StaggerUntil;
}

void ASlasherCharacterBase::SetHealth(float NewHealth)
{
	Health = FMath::Clamp(NewHealth, 0.f, MaxHealth);
	OnHealthChanged.Broadcast(Health, MaxHealth);
}

void ASlasherCharacterBase::Heal(float Amount)
{
	if (!bDead && Amount > 0.f)
	{
		SetHealth(Health + Amount);
	}
}

// ------------------------------------------------------------------ Animation

float ASlasherCharacterBase::PlayAnim(UAnimSequence* Anim, float PlayRate, bool bLoop)
{
	if (!Anim)
	{
		return 0.f;
	}

	const float Rate = FMath::Max(PlayRate, 0.05f);
	GetMesh()->PlayAnimation(Anim, bLoop);
	GetMesh()->SetPlayRate(Rate);
	CurrentLoopAnim = bLoop ? Anim : nullptr;

	const float Duration = Anim->GetPlayLength() / Rate;
	if (!bLoop && GetWorld())
	{
		BusyUntil = GetWorld()->GetTimeSeconds() + Duration;
	}
	return Duration;
}

void ASlasherCharacterBase::UpdateLocomotionAnim()
{
	if (bDead || !GetWorld() || GetWorld()->GetTimeSeconds() < BusyUntil)
	{
		return;
	}

	const bool bMoving = GetVelocity().Size2D() > MoveAnimSpeedThreshold;
	UAnimSequence* Wanted = (bMoving && MoveAnim) ? MoveAnim.Get() : IdleAnim.Get();
	if (Wanted && Wanted != CurrentLoopAnim)
	{
		CurrentLoopAnim = Wanted;
		GetMesh()->PlayAnimation(Wanted, true);
		GetMesh()->SetPlayRate(1.f);
	}
}

// ------------------------------------------------------------------ Attacks

bool ASlasherCharacterBase::BeginAttack(UAnimSequence* Anim, float PlayRate, float HitFraction, float Damage, float Range, float Radius, float Knockback)
{
	if (bDead || !Anim || !GetWorld())
	{
		return false;
	}

	CancelAttack();

	CurrentDamage = Damage;
	CurrentRange = Range;
	CurrentRadius = Radius;
	CurrentKnockback = Knockback;
	bAttacking = true;

	const float Duration = PlayAnim(Anim, PlayRate, false);
	PlayRandomSound(SwingSounds, GetActorLocation());

	FTimerManager& TM = GetWorldTimerManager();
	TM.SetTimer(HitFrameTimer, this, &ASlasherCharacterBase::HitFrameTimerCallback, FMath::Max(Duration * HitFraction, 0.01f), false);
	TM.SetTimer(AttackEndTimer, this, &ASlasherCharacterBase::AttackEndTimerCallback, FMath::Max(Duration, 0.02f), false);
	return true;
}

void ASlasherCharacterBase::CancelAttack()
{
	bAttacking = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HitFrameTimer);
		World->GetTimerManager().ClearTimer(AttackEndTimer);
	}
}

void ASlasherCharacterBase::HitFrameTimerCallback()
{
	if (!bDead && bAttacking)
	{
		OnAttackHitFrame();
	}
}

void ASlasherCharacterBase::AttackEndTimerCallback()
{
	if (bAttacking)
	{
		bAttacking = false;
		if (!bDead)
		{
			OnAttackFinished();
		}
	}
}

void ASlasherCharacterBase::OnAttackHitFrame()
{
	ApplyMeleeDamage(CurrentDamage, CurrentRange, CurrentRadius, CurrentKnockback);
}

void ASlasherCharacterBase::OnAttackFinished()
{
}

int32 ASlasherCharacterBase::ApplyMeleeDamage(float Damage, float Range, float Radius, float Knockback)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return 0;
	}

	if (bIsPlayerTeam)
	{
		Damage *= USlasherVisualSettings::Get()->HeroDamage;
	}
	else
	{
		Damage *= DamageScale * USlasherVisualSettings::Get()->GetEnemyDamageMultiplier();
	}

	const FVector Center = GetActorLocation() + GetActorForwardVector() * Range;

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SlasherMelee), false, this);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(Radius), QueryParams);

	TSet<ASlasherCharacterBase*> Victims;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ASlasherCharacterBase* Other = Cast<ASlasherCharacterBase>(Overlap.GetActor());
		if (Other && Other != this && !Other->IsDead() && Other->bIsPlayerTeam != bIsPlayerTeam)
		{
			Victims.Add(Other);
		}
	}

	int32 Hits = 0;
	for (ASlasherCharacterBase* Victim : Victims)
	{
		const float Dealt = Victim->TakeDamage(Damage, FDamageEvent(), GetController(), this);
		if (Dealt > 0.f)
		{
			++Hits;
			PlayRandomSound(ImpactSounds, Victim->GetActorLocation());
			if (Knockback > 0.f && !Victim->IsDead())
			{
				Victim->ApplyKnockback((Victim->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(), Knockback);
			}
		}
	}
	return Hits;
}

void ASlasherCharacterBase::ApplyKnockback(const FVector& Direction, float Strength)
{
	const float Scaled = Strength * KnockbackMultiplier;
	if (Scaled > 1.f)
	{
		LaunchCharacter(Direction * Scaled, true, false);
	}
}

// ------------------------------------------------------------------ Damage

float ASlasherCharacterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || DamageAmount <= 0.f || !GetWorld())
	{
		return 0.f;
	}

	// Subclasses can grant temporary invulnerability (hero dash) by overriding TakeDamage first.
	Health = FMath::Clamp(Health - DamageAmount, 0.f, MaxHealth);

	const FVector Direction = DamageCauser
		? (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D()
		: -GetActorForwardVector();

	SpawnFloorBlood(HitBloodFX, Direction);
	if (DamageNumberClass && USlasherVisualSettings::Get()->bShowDamageNumbers)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (ASlasherDamageNumber* Number = GetWorld()->SpawnActor<ASlasherDamageNumber>(DamageNumberClass, GetActorLocation() + FVector(0.f, 0.f, 120.f), FRotator::ZeroRotator, Params))
		{
			Number->SetAmount(DamageAmount, bIsPlayerTeam);
		}
	}
	PlayRandomSound(HurtSounds, GetActorLocation(), ESlasherSoundKind::Voice);

	OnHealthChanged.Broadcast(Health, MaxHealth);
	ReceiveDamaged(DamageAmount, Health);

	if (Health <= 0.f)
	{
		Die();
	}
	else if (HitAnim && FMath::FRand() < StaggerChance)
	{
		CancelAttack();
		const float Duration = PlayAnim(HitAnim, HitAnimPlayRate, false);
		StaggerUntil = GetWorld()->GetTimeSeconds() + Duration;
	}
	return DamageAmount;
}

void ASlasherCharacterBase::Die()
{
	if (bDead)
	{
		return;
	}
	bDead = true;
	CancelAttack();

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	PlayAnim(DeathAnim, 1.f, false);
	BusyUntil = TNumericLimits<float>::Max();

	PlayRandomSound(DeathSounds, GetActorLocation(), ESlasherSoundKind::Voice);
	SpawnFloorBlood(DeathBloodFX, -GetActorForwardVector());

	Health = 0.f;
	OnHealthChanged.Broadcast(Health, MaxHealth);
	OnDied.Broadcast(this);
	ReceiveDied();

	if (CorpseLifetime > 0.f && !bIsPlayerTeam)
	{
		SetLifeSpan(CorpseLifetime);
	}
}

// ------------------------------------------------------------------ Feedback

void ASlasherCharacterBase::PlayRandomSound(const TArray<TObjectPtr<USoundBase>>& Sounds, const FVector& Location, ESlasherSoundKind Kind) const
{
	if (Sounds.Num() == 0)
	{
		return;
	}
	USoundBase* Sound = Sounds[FMath::RandRange(0, Sounds.Num() - 1)];
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location, SoundVolume * USlasherVisualSettings::Get()->GetSfxGain(Kind));
	}
}

void ASlasherCharacterBase::SpawnFloorBlood(UNiagaraSystem* System, const FVector& Direction) const
{
	UWorld* World = GetWorld();
	if (!System || !World || !USlasherVisualSettings::Get()->bShowBlood)
	{
		return;
	}

	// Drop the effect on the floor under the feet.
	FVector Location = GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	FHitResult Hit;
	const FVector Start = GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, 600.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SlasherBloodTrace), false, this);
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		Location = Hit.ImpactPoint;
	}
	Location.Z += 2.f;

	const FRotator Rotation = FRotator(0.f, Direction.IsNearlyZero() ? FMath::FRandRange(0.f, 360.f) : Direction.Rotation().Yaw, 0.f);
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, System, Location, Rotation, FVector(BloodScale * USlasherVisualSettings::Get()->BloodAmount), true, true);
}
