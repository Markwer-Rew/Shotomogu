#include "Gameplay/HookPullComponent.h"

#include "GameFramework/Character.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

UHookPullComponent::UHookPullComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

void UHookPullComponent::StartPull(const FVector& InTarget, float InSpeed, float InStopDistance, float InMaxDuration)
{
	Target = InTarget;
	Speed = FMath::Max(1.0f, InSpeed);
	StopDistance = FMath::Max(1.0f, InStopDistance);
	MaxDuration = FMath::Max(0.1f, InMaxDuration);
	Elapsed = 0.0f;
	StuckTicks = 0;
	bPulling = true;
	SetComponentTickEnabled(true);
	SetInputLocked(true);
}

void UHookPullComponent::SetInputLocked(bool bLocked)
{
	if (bLocked)
	{
		if (APlayerController* PlayerController = LockedController.IsValid() ? LockedController.Get() : nullptr)
		{
			PlayerController->SetIgnoreMoveInput(bLocked);
			PlayerController->SetIgnoreLookInput(bLocked);
			return;
		}

		if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			if (APlayerController* PlayerController = Cast<APlayerController>(Character->GetController()))
			{
				LockedController = PlayerController;
				PlayerController->SetIgnoreMoveInput(true);
				PlayerController->SetIgnoreLookInput(true);
			}
		}
		return;
	}

	if (APlayerController* PlayerController = LockedController.Get())
	{
		PlayerController->SetIgnoreMoveInput(false);
		PlayerController->SetIgnoreLookInput(false);
	}
	LockedController = nullptr;
}

void UHookPullComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetInputLocked(false);
	Super::EndPlay(EndPlayReason);
}

void UHookPullComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bPulling)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		FinishPull();
		return;
	}

	Elapsed += DeltaTime;

	const FVector Location = Owner->GetActorLocation();
	FVector ToTarget = Target - Location;
	const float Distance = ToTarget.Size();

	if (Distance <= StopDistance || Elapsed >= MaxDuration)
	{
		FinishPull();
		return;
	}

	const FVector Direction = ToTarget / Distance;
	const float Step = FMath::Min(Speed * DeltaTime, Distance - StopDistance);

	Owner->SetActorLocation(Location + Direction * Step, true);

	const float Moved = FVector::Dist(Location, Owner->GetActorLocation());
	if (Moved < Step * 0.25f)
	{
		++StuckTicks;
		if (StuckTicks > 10)
		{
			// Blocked by geometry - stop instead of grinding against a wall.
			FinishPull();
			return;
		}
	}
	else
	{
		StuckTicks = 0;
	}

	if (ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->Velocity = FVector::ZeroVector;
		}
	}
}

void UHookPullComponent::FinishPull()
{
	bPulling = false;

	if (AActor* Owner = GetOwner())
	{
		if (ACharacter* Character = Cast<ACharacter>(Owner))
		{
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Movement->StopMovementImmediately();
				// Do not leave the player hanging in flying mode after the pull.
				Movement->SetMovementMode(MOVE_Walking);
			}
		}

		// Hide the hook cable as soon as the pull ends instead of waiting for the ability to finish.
		TArray<UActorComponent*> Components;
		Owner->GetComponents(UPrimitiveComponent::StaticClass(), Components);
		for (UActorComponent* Component : Components)
		{
			if (Component && Component->GetClass()->GetName().Contains(TEXT("Cable")))
			{
				if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Component))
				{
					Primitive->SetVisibility(false);
				}
			}
		}
	}

	SetInputLocked(false);
	DestroyComponent();
}
