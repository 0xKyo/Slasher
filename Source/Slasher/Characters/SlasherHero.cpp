#include "SlasherHero.h"

#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "SlasherGameMode.h"
#include "SlasherVisualSettings.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "SlasherEnemy.h"
#include "TimerManager.h"

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<int32> CVarSlasherAutoPlay(
	TEXT("Slasher.AutoPlay"), 0, TEXT("Development: 1 = the hero walks to the nearest enemy and attacks by itself."));
#endif

ASlasherHero::ASlasherHero()
{
	bIsPlayerTeam = true;
	MaxHealth = 150.f;
	MoveSpeed = 620.f;
	AttackDamage = 30.f;
	AttackRange = 110.f;
	AttackRadius = 150.f;
	AttackHitFraction = 0.35f;
	AttackPlayRate = 1.25f;
	StaggerChance = 0.f;
	CorpseLifetime = 0.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 8.f;
	CameraBoom->TargetArmLength = CameraDistance;
	CameraBoom->SetRelativeRotation(FRotator(CameraPitch, CameraYaw, 0.f));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	Camera->FieldOfView = CameraFieldOfView;

	WeaponTrail = CreateDefaultSubobject<UNiagaraComponent>(TEXT("WeaponTrail"));
	WeaponTrail->SetupAttachment(Weapon);
	WeaponTrail->SetAutoActivate(false);
	WeaponTrail->SetRelativeLocation(FVector(0.f, 100.f, 0.f));
}

void ASlasherHero::BeginPlay()
{
	Super::BeginPlay();

	CameraBoom->TargetArmLength = CameraDistance;
	CameraBoom->SetWorldRotation(FRotator(CameraPitch, CameraYaw, 0.f));
	Camera->SetFieldOfView(CameraFieldOfView);

	if (CellShadeMaterial)
	{
		CellShadeMID = UMaterialInstanceDynamic::Create(CellShadeMaterial, this);
		Camera->PostProcessSettings.AddBlendable(CellShadeMID, 1.f);
	}

	if (VignetteMaterial)
	{
		VignetteMID = UMaterialInstanceDynamic::Create(VignetteMaterial, this);
		Camera->PostProcessSettings.AddBlendable(VignetteMID, 1.f);
	}
	ApplyVisualSettings();

	OnHealthChanged.Broadcast(Health, MaxHealth);
}

void ASlasherHero::ApplyVisualSettings()
{
	const USlasherVisualSettings* S = USlasherVisualSettings::Get();
	if (VignetteMID)
	{
		VignetteMID->SetScalarParameterValue(TEXT("BlurStrength"), S->VignetteStrength * VignetteMaxBlurPixels);
		VignetteMID->SetScalarParameterValue(TEXT("ClearRadius"), FMath::Lerp(0.25f, 1.3f, S->VignetteSize));
		VignetteMID->SetScalarParameterValue(TEXT("Softness"), FMath::Lerp(0.15f, 1.0f, S->VignetteSoftness));
	}
	if (CellShadeMID)
	{
		CellShadeMID->SetScalarParameterValue(TEXT("OutlineThickness"), S->OutlineThickness);
		CellShadeMID->SetScalarParameterValue(TEXT("Bands"), FMath::RoundToFloat(S->ColorBands));
		CellShadeMID->SetScalarParameterValue(TEXT("Saturation"), S->Saturation);
		// UnderworldTint 0 = neutral, 1 = the red grade of the material.
		CellShadeMID->SetVectorParameterValue(TEXT("UnderworldTint"), FMath::Lerp(FLinearColor::White, FLinearColor(1.0f, 0.80f, 0.66f, 1.f), S->UnderworldTint));
	}

	// Brightness and contrast: the camera's own color grading.
	FPostProcessSettings& PP = Camera->PostProcessSettings;
	PP.bOverride_ColorGain = true;
	PP.ColorGain = FVector4(S->Brightness, S->Brightness, S->Brightness, 1.0);
	PP.bOverride_ColorContrast = true;
	PP.ColorContrast = FVector4(S->Contrast, S->Contrast, S->Contrast, 1.0);

	CameraBoom->TargetArmLength = CameraDistance * S->CameraZoom;

	if (!S->bShowWeaponTrail)
	{
		SetTrailActive(false);
	}
}

void ASlasherHero::PlaySoundPreview(ESlasherSoundKind Kind)
{
	const TArray<TObjectPtr<USoundBase>>& Pool = Kind == ESlasherSoundKind::Combat ? ImpactSounds : HurtSounds;
	PlayRandomSound(Pool, GetActorLocation(), Kind);
}

FVector ASlasherHero::ReadMoveInput() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return FVector::ZeroVector;
	}

	FVector Input = FVector::ZeroVector;
	const USlasherVisualSettings* S = USlasherVisualSettings::Get();
	if (PC->IsInputKeyDown(S->MoveUpKey)    || PC->IsInputKeyDown(EKeys::Up))    { Input.X += 1.f; }
	if (PC->IsInputKeyDown(S->MoveDownKey)  || PC->IsInputKeyDown(EKeys::Down))  { Input.X -= 1.f; }
	if (PC->IsInputKeyDown(S->MoveRightKey) || PC->IsInputKeyDown(EKeys::Right)) { Input.Y += 1.f; }
	if (PC->IsInputKeyDown(S->MoveLeftKey)  || PC->IsInputKeyDown(EKeys::Left))  { Input.Y -= 1.f; }

	if (Input.IsNearlyZero())
	{
		return FVector::ZeroVector;
	}
	return FRotator(0.f, CameraYaw, 0.f).RotateVector(Input).GetSafeNormal();
}

bool ASlasherHero::GetCursorGroundPoint(FVector& OutPoint) const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	FVector Origin, Direction;
	if (!PC || !PC->DeprojectMousePositionToWorld(Origin, Direction))
	{
		return false;
	}

	const FPlane GroundPlane(GetActorLocation(), FVector::UpVector);
	if (FMath::Abs(Direction.Z) < KINDA_SMALL_NUMBER)
	{
		return false;
	}
	OutPoint = FMath::LinePlaneIntersection(Origin, Origin + Direction * 100000.0, GroundPlane);
	return true;
}

void ASlasherHero::FaceDirection(const FVector& Direction, float DeltaSeconds, float InterpSpeed)
{
	if (Direction.IsNearlyZero())
	{
		return;
	}
	const FRotator Target(0.f, Direction.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Target, DeltaSeconds, InterpSpeed));
}

void ASlasherHero::FaceCursorInstant()
{
	FVector Point;
	if (GetCursorGroundPoint(Point))
	{
		// Aim assist: snap to the living enemy closest to the cursor, if one is within reach.
		const float AssistRadius = USlasherVisualSettings::Get()->AimAssist * 450.f;
		if (AssistRadius > 1.f)
		{
			ASlasherEnemy* Best = nullptr;
			float BestDist = AssistRadius;
			for (TActorIterator<ASlasherEnemy> It(GetWorld()); It; ++It)
			{
				const float Dist = FVector::Dist2D(It->GetActorLocation(), Point);
				if (!It->IsDead() && Dist < BestDist)
				{
					BestDist = Dist;
					Best = *It;
				}
			}
			if (Best)
			{
				Point = Best->GetActorLocation();
			}
		}
		const FVector Direction = (Point - GetActorLocation()).GetSafeNormal2D();
		if (!Direction.IsNearlyZero())
		{
			SetActorRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));
		}
	}
}

void ASlasherHero::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bDead)
	{
		return;
	}

	if (WeaponTrail && WeaponTrail->IsActive() && !bAttacking)
	{
		SetTrailActive(false);
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	FVector MoveDir = ReadMoveInput();
	const float Now = GetWorld()->GetTimeSeconds();

#if !UE_BUILD_SHIPPING
	if (CVarSlasherAutoPlay.GetValueOnGameThread() != 0)
	{
		ASlasherEnemy* Nearest = nullptr;
		float Best = TNumericLimits<float>::Max();
		for (TActorIterator<ASlasherEnemy> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead() && FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < Best)
			{
				Best = FVector::DistSquared(It->GetActorLocation(), GetActorLocation());
				Nearest = *It;
			}
		}
		if (Nearest && !bAttacking && !bDashing && !IsStaggered())
		{
			FVector To = (Nearest->GetActorLocation() - GetActorLocation());
			To.Z = 0.f;
			if (To.Size() > 190.f)
			{
				MoveDir = To.GetSafeNormal();
			}
			else
			{
				SetActorRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
				StartAttack();
			}
		}
	}
#endif

	if (PC->WasInputKeyJustPressed(USlasherVisualSettings::Get()->DashKey) && Now >= NextDashTime && !IsStaggered())
	{
		StartDash(MoveDir.IsNearlyZero() ? GetActorForwardVector() : MoveDir);
	}

	if (PC->WasInputKeyJustPressed(USlasherVisualSettings::Get()->RollKey) && Now >= NextDashTime && !IsStaggered())
	{
		StartRoll(MoveDir.IsNearlyZero() ? GetActorForwardVector() : MoveDir);
	}

	if (PC->WasInputKeyJustPressed(USlasherVisualSettings::Get()->AttackKey) && !bDashing && !IsStaggered())
	{
		if (bAttacking)
		{
			bAttackBuffered = true;
		}
		else
		{
			StartAttack();
		}
	}

	if (bDashing)
	{
		// Evade: keep moving at evade speed; the roll can be steered with the movement keys.
		if (EvadeSteerRate > 0.f && !MoveDir.IsNearlyZero())
		{
			const FRotator Current = EvadeDirection.Rotation();
			const FRotator Wanted = MoveDir.Rotation();
			EvadeDirection = FRotator(0.f, FMath::RInterpConstantTo(Current, Wanted, DeltaSeconds, EvadeSteerRate).Yaw, 0.f).Vector();
		}
		AddMovementInput(EvadeDirection, 1.f);
		SetActorRotation(FRotator(0.f, EvadeDirection.Rotation().Yaw, 0.f));
	}
	else if (!bAttacking && !IsStaggered())
	{
		if (!MoveDir.IsNearlyZero())
		{
			AddMovementInput(MoveDir, 1.f);
			FaceDirection(MoveDir, DeltaSeconds, 1080.f);
		}
	}
}

float ASlasherHero::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bInvulnerable || USlasherVisualSettings::Get()->bGodMode)
	{
		return 0.f;
	}
	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

// ------------------------------------------------------------------ Attack

void ASlasherHero::StartAttack()
{
	if (AttackAnims.Num() == 0 || bDead)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastAttackEndTime > ComboResetTime)
	{
		ComboIndex = 0;
	}

	bAttackBuffered = false;
	bool bAutoAim = false;
#if !UE_BUILD_SHIPPING
	bAutoAim = CVarSlasherAutoPlay.GetValueOnGameThread() != 0;
#endif
	if (!bAutoAim)
	{
		FaceCursorInstant();
	}

	const int32 Step = ComboIndex % AttackAnims.Num();
	const float Damage = AttackDamage * (1.f + ComboDamageBonus * Step);

	if (BeginAttack(AttackAnims[Step], AttackPlayRate, AttackHitFraction, Damage, AttackRange, AttackRadius, AttackKnockback))
	{
		++ComboIndex;
		SetTrailActive(true);
		LaunchCharacter(GetActorForwardVector() * AttackLungeSpeed, true, false);
	}
}

void ASlasherHero::OnAttackHitFrame()
{
	Super::OnAttackHitFrame();
}

void ASlasherHero::OnAttackFinished()
{
	LastAttackEndTime = GetWorld()->GetTimeSeconds();
	BusyUntil = LastAttackEndTime;
	SetTrailActive(false);

	if (bAttackBuffered)
	{
		StartAttack();
	}
}

void ASlasherHero::SetTrailActive(bool bActive)
{
	if (!WeaponTrail)
	{
		return;
	}
	if (bActive && USlasherVisualSettings::Get()->bShowWeaponTrail)
	{
		WeaponTrail->Activate(true);
	}
	else
	{
		WeaponTrail->Deactivate();
	}
}

// ------------------------------------------------------------------ Dash

void ASlasherHero::StartDash(const FVector& Direction)
{
	StartEvade(Direction, DashAnim, DashSpeed, DashDuration, DashCooldown, 0.f);
}

void ASlasherHero::StartRoll(const FVector& Direction)
{
	StartEvade(Direction, RollAnim ? RollAnim.Get() : DashAnim.Get(), RollSpeed, RollDuration, RollCooldown, RollSteerRate);
}

void ASlasherHero::StartEvade(const FVector& Direction, UAnimSequence* Anim, float Speed, float Duration, float Cooldown, float SteerRate)
{
	if (bDashing)
	{
		return;
	}
	CancelAttack();
	bAttackBuffered = false;
	bDashing = true;
	bInvulnerable = true;

	const FVector Flat = Direction.GetSafeNormal2D();
	EvadeDirection = Flat;
	EvadeSpeed = Speed;
	EvadeSteerRate = SteerRate;
	SetActorRotation(FRotator(0.f, Flat.Rotation().Yaw, 0.f));

	UCharacterMovementComponent* Move = GetCharacterMovement();
	SavedMaxAcceleration = Move->MaxAcceleration;
	Move->MaxWalkSpeed = Speed;
	Move->MaxAcceleration = 20000.f;
	Move->Velocity = Flat * Speed;

	if (Anim)
	{
		// Squeeze the animation into the evade window.
		PlayAnim(Anim, Anim->GetPlayLength() / FMath::Max(Duration * 1.1f, 0.05f), false);
	}
	PlayRandomSound(DashSounds, GetActorLocation(), ESlasherSoundKind::Combat);

	NextDashTime = GetWorld()->GetTimeSeconds() + Cooldown;
	GetWorldTimerManager().SetTimer(DashTimer, this, &ASlasherHero::EndDash, Duration, false);
}

void ASlasherHero::EndDash()
{
	bDashing = false;
	bInvulnerable = false;
	BusyUntil = GetWorld()->GetTimeSeconds();
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = MoveSpeed;
	Move->MaxAcceleration = SavedMaxAcceleration > 0.f ? SavedMaxAcceleration : Move->MaxAcceleration;
	Move->Velocity *= 0.35f;
}

void ASlasherHero::Die()
{
	SetTrailActive(false);
	bInvulnerable = false;
	bDashing = false;
	Super::Die();

	if (ASlasherGameMode* GM = GetWorld()->GetAuthGameMode<ASlasherGameMode>())
	{
		GM->HandleHeroDied();
	}
}
