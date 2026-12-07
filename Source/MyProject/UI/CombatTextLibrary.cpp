#include "UI/CombatTextLibrary.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "UI/CombatTextSubsystem.h"

void UCombatTextLibrary::ShowDamageNumber(AActor* DamagedActor, float Damage)
{
	if (!DamagedActor)
	{
		return;
	}

	FVector Location = DamagedActor->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(DamagedActor))
	{
		if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			Location.Z += Capsule->GetScaledCapsuleHalfHeight() * 1.1f;
		}
	}
	else
	{
		FVector Origin;
		FVector Extent;
		DamagedActor->GetActorBounds(true, Origin, Extent);
		Location = Origin + FVector(0.0f, 0.0f, Extent.Z * 0.5f);
	}

	Location += FVector(
		FMath::FRandRange(-25.0f, 25.0f),
		FMath::FRandRange(-25.0f, 25.0f),
		FMath::FRandRange(0.0f, 15.0f));

	ShowDamageNumberAt(DamagedActor, Damage, Location);
}

void UCombatTextLibrary::ShowDamageNumberAt(AActor* DamagedActor, float Damage, FVector WorldLocation)
{
	if (!DamagedActor)
	{
		return;
	}

	UWorld* World = DamagedActor->GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	if (UCombatTextSubsystem* Subsystem = World->GetSubsystem<UCombatTextSubsystem>())
	{
		Subsystem->ShowDamage(DamagedActor, Damage, WorldLocation);
	}
}
