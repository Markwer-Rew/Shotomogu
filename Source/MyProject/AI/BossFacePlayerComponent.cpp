#include "AI/BossFacePlayerComponent.h"

#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

UBossFacePlayerComponent::UBossFacePlayerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UBossFacePlayerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Owner || !Player)
	{
		return;
	}

	FVector ToPlayer = Player->GetActorLocation() - Owner->GetActorLocation();
	ToPlayer.Z = 0.0f;
	if (ToPlayer.SizeSquared() > FMath::Square(MaxDistance) || ToPlayer.IsNearlyZero())
	{
		bFacingPlayer = false;
		YawError = 0.0f;
		return;
	}

	const FRotator Current = Owner->GetActorRotation();
	const float DesiredYaw = ToPlayer.Rotation().Yaw + FacingYawOffset;
	YawError = FRotator::NormalizeAxis(DesiredYaw - Current.Yaw);
	const float Step = FMath::Clamp(YawError, -RotationSpeed * DeltaTime, RotationSpeed * DeltaTime);
	Owner->SetActorRotation(FRotator(0.0f, Current.Yaw + Step, 0.0f));
	bFacingPlayer = FMath::Abs(YawError) < 5.0f;
}
