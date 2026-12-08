#include "Effects/EffectLibrary.h"

#include "Components/SkeletalMeshComponent.h"
#include "Effects/LightningBeamActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace
{
	FVector ComputeBeamStart(AActor* SourceActor, const FVector& Fallback)
	{
		if (!SourceActor)
		{
			return Fallback;
		}

		if (const ACharacter* Character = Cast<ACharacter>(SourceActor))
		{
			if (const USkeletalMeshComponent* SkeletalMesh = Character->GetMesh())
			{
				static const FName HandSocketName(TEXT("hand_r"));
				if (SkeletalMesh->DoesSocketExist(HandSocketName))
				{
					return SkeletalMesh->GetSocketLocation(HandSocketName) + Character->GetActorForwardVector() * 10.0f;
				}
			}
		}

		return SourceActor->GetActorLocation()
			+ SourceActor->GetActorForwardVector() * 55.0f
			+ SourceActor->GetActorRightVector() * 18.0f
			+ FVector(0.0f, 0.0f, 18.0f);
	}
}

void UEffectLibrary::SpawnLightningBeam(UObject* WorldContextObject, AActor* SourceActor, FVector TraceStart, FVector TraceEnd, bool bHit, FVector HitLocation)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	const FVector HandStart = ComputeBeamStart(SourceActor, TraceStart);

	// When the shot is traced from a clone muzzle (close to the shooter), start the
	// beam exactly there. Camera traces stay much farther away and keep the hand start.
	FVector BeamStart = HandStart;
	if (SourceActor && !TraceStart.IsNearlyZero())
	{
		const float DistanceToSource = FVector::Dist(TraceStart, SourceActor->GetActorLocation());
		if (DistanceToSource < 250.0f)
		{
			BeamStart = TraceStart;
		}
	}

	const FVector BeamEnd = bHit ? HitLocation : TraceEnd;

	if (FVector::DistSquared(BeamStart, BeamEnd) < 100.0f)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = SourceActor;

	if (ALightningBeamActor* Beam = World->SpawnActor<ALightningBeamActor>(ALightningBeamActor::StaticClass(), BeamStart, FRotator::ZeroRotator, SpawnParams))
	{
		Beam->Init(BeamStart, BeamEnd, TraceStart);
	}
}
