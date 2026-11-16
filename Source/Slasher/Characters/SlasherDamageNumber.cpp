#include "SlasherDamageNumber.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

ASlasherDamageNumber::ASlasherDamageNumber()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Text = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Text"));
	Text->SetupAttachment(GetRootComponent());
	Text->SetHorizontalAlignment(EHTA_Center);
	Text->SetVerticalAlignment(EVRTA_TextCenter);
	Text->SetCastShadow(false);
	Text->SetGenerateOverlapEvents(false);
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASlasherDamageNumber::SetAmount(float Amount, bool bAgainstHero)
{
	BaseColor = bAgainstHero ? HeroHitColor : EnemyHitColor;
	Text->SetText(FText::AsNumber(FMath::CeilToInt(Amount)));
	Text->SetWorldSize(TextSize);
	Text->SetTextRenderColor(BaseColor);
}

void ASlasherDamageNumber::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Age += DeltaSeconds;
	if (Age >= Lifetime)
	{
		Destroy();
		return;
	}

	AddActorWorldOffset(FVector(0.f, 0.f, RiseSpeed * DeltaSeconds));

	if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const FRotator CamRot = Cam->GetCameraRotation();
		SetActorRotation(FRotator(-CamRot.Pitch, CamRot.Yaw + 180.f, 0.f));
	}

	FColor Faded = BaseColor;
	Faded.A = static_cast<uint8>(255.f * (1.f - FMath::Square(Age / Lifetime)));
	Text->SetTextRenderColor(Faded);
}
