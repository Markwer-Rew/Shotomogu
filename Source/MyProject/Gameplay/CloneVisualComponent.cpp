#include "Gameplay/CloneVisualComponent.h"

#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Effects/CloneVisualActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

UCloneVisualComponent::UCloneVisualComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

void UCloneVisualComponent::BeginClones()
{
	StopClones();

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	ACharacter* Character = Cast<ACharacter>(Owner);
	if (!Owner || !World || !Character)
	{
		return;
	}

	SourceMesh = Character->GetMesh();
	if (!SourceMesh.IsValid())
	{
		return;
	}

	TimeLeft = 30.0f;

	// Find the Clone0 / Clone1 scene components on the player.
	if (AActor* OwnerActor = GetOwner())
	{
		TArray<UActorComponent*> Components;
		OwnerActor->GetComponents(USceneComponent::StaticClass(), Components);
		for (UActorComponent* Component : Components)
		{
			if (!Component)
			{
				continue;
			}
			const FString Name = Component->GetName();
			if (Name == TEXT("Clone0") || Name == TEXT("Clone1"))
			{
				ClonePoints.Add(Cast<USceneComponent>(Component));
			}
		}
	}

	// Detach the clone points from the camera so they can follow the visible clones.
	for (const TWeakObjectPtr<USceneComponent>& Point : ClonePoints)
	{
		if (Point.IsValid())
		{
			Point->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Owner;

	for (const TWeakObjectPtr<USceneComponent>& Point : ClonePoints)
	{
		if (!Point.IsValid())
		{
			continue;
		}
		if (ACloneVisualActor* Clone = World->SpawnActor<ACloneVisualActor>(ACloneVisualActor::StaticClass(), Point->GetComponentLocation(), Owner->GetActorRotation(), SpawnParams))
		{
			Clone->Init(SourceMesh.Get());
			Clones.Add(Clone);
		}
	}

	UpdateClones();
}

void UCloneVisualComponent::UpdateClones()
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	// Clones stand right next to the player and always face the same direction.
	const FVector OwnerLocation = Owner->GetActorLocation();
	const FRotator OwnerRotation = Owner->GetActorRotation();

	const float SideOffsets[] = { -65.0f, 65.0f };

	for (int32 Index = 0; Index < Clones.Num(); ++Index)
	{
		ACloneVisualActor* Clone = Clones[Index].Get();
		if (!Clone)
		{
			continue;
		}
		const float Side = SideOffsets[Index % 2];
		const FVector Offset = OwnerRotation.RotateVector(FVector(-8.0f, Side, 0.0f));
		Clone->SetActorLocationAndRotation(OwnerLocation + Offset, OwnerRotation);
	}

	// Drive the player Clone0/Clone1 points so GA_Shoot fires from the visible clones.
	const int32 PointCount = FMath::Min(Clones.Num(), ClonePoints.Num());
	for (int32 Index = 0; Index < PointCount; ++Index)
	{
		ACloneVisualActor* Clone = Clones[Index].Get();
		USceneComponent* Point = ClonePoints[Index].Get();
		if (Clone && Point)
		{
			Point->SetWorldLocationAndRotation(Clone->GetMuzzleLocation(), OwnerRotation);
		}
	}
}

void UCloneVisualComponent::StopClones()
{
	for (const TWeakObjectPtr<ACloneVisualActor>& Clone : Clones)
	{
		if (ACloneVisualActor* Actor = Clone.Get())
		{
			Actor->Destroy();
		}
	}
	Clones.Reset();
	ClonePoints.Reset();
	TimeLeft = 0.0f;
}

void UCloneVisualComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (Clones.Num() == 0)
	{
		return;
	}

	TimeLeft -= DeltaTime;
	if (TimeLeft <= 0.0f)
	{
		StopClones();
		return;
	}

	UpdateClones();
}

void UCloneVisualComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopClones();
	Super::EndPlay(EndPlayReason);
}
