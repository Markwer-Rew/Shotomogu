#include "AI/WanderComponent.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"

UWanderComponent::UWanderComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

void UWanderComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		CachedMovement = Character->GetCharacterMovement();
		if (CachedMovement)
		{
			DefaultWalkSpeed = CachedMovement->MaxWalkSpeed;
		}
	}
}

bool UWanderComponent::IsPassive(AAIController* AIController) const
{
	UBlackboardComponent* Blackboard = AIController ? AIController->GetBlackboardComponent() : nullptr;
	if (!Blackboard)
	{
		return false;
	}

	// E_AIStates::Passive == 0.
	return Blackboard->GetValueAsEnum(TEXT("States")) == 0;
}

void UWanderComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return;
	}

	AAIController* AIController = Cast<AAIController>(Pawn->GetController());

	// Pause between patrol legs so it reads as patrol walking instead of constant running.
	if (PauseTimeLeft > 0.0f)
	{
		PauseTimeLeft -= DeltaTime;
		return;
	}

	if (bDirectWalking)
	{
		// Abort immediately if the AI stopped being passive.
		if (AIController && !IsPassive(AIController))
		{
			bDirectWalking = false;
			return;
		}

		DirectTimeLeft -= DeltaTime;
		FVector ToTarget = DirectTarget - Pawn->GetActorLocation();
		ToTarget.Z = 0.0f;

		if (DirectTimeLeft <= 0.0f || ToTarget.SizeSquared() < FMath::Square(80.0f))
		{
			bDirectWalking = false;
			PauseTimeLeft = FMath::FRandRange(PauseTimeRange.X, PauseTimeRange.Y);
		}
		else
		{
			Pawn->AddMovementInput(ToTarget.GetSafeNormal(), 1.0f);
		}
		return;
	}

	CheckTimer += DeltaTime;
	if (CheckTimer < UpdateInterval)
	{
		return;
	}
	CheckTimer = 0.0f;

	if (!AIController)
	{
		return;
	}

	UBlackboardComponent* Blackboard = AIController->GetBlackboardComponent();
	if (!Blackboard)
	{
		return;
	}

	if (!IsPassive(AIController))
	{
		// Restore the normal walking speed for combat, but only if we were the ones slowing it down.
		if (CachedMovement && bSpeedOverridden && FMath::IsNearlyEqual(CachedMovement->MaxWalkSpeed, PassiveWalkSpeed))
		{
			CachedMovement->MaxWalkSpeed = DefaultWalkSpeed;
			bSpeedOverridden = false;
		}
		return;
	}

	if (CachedMovement && !FMath::IsNearlyEqual(CachedMovement->MaxWalkSpeed, PassiveWalkSpeed))
	{
		if (!bSpeedOverridden)
		{
			DefaultWalkSpeed = CachedMovement->MaxWalkSpeed;
		}
		CachedMovement->MaxWalkSpeed = PassiveWalkSpeed;
		bSpeedOverridden = true;
	}

	if (AIController->GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return;
	}

	if (Pawn->GetVelocity().SizeSquared2D() > FMath::Square(IdleSpeedThreshold))
	{
		return;
	}

	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation RandomPoint;
	if (NavSystem && NavSystem->GetRandomReachablePointInRadius(Pawn->GetActorLocation(), WanderRadius, RandomPoint))
	{
		Blackboard->SetValueAsVector(TEXT("PointOfInterest"), RandomPoint.Location);
		return;
	}

	// No nav mesh around here - walk to a random floor point directly.
	StartDirectWalk(Pawn);
}

void UWanderComponent::StartDirectWalk(APawn* Pawn)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float Angle = FMath::FRandRange(0.0f, 2.0f * PI);
	const float Distance = FMath::FRandRange(400.0f, WanderRadius);
	const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
	const FVector Start = Pawn->GetActorLocation() + Direction * Distance + FVector(0.0f, 0.0f, 400.0f);
	const FVector End = Start - FVector(0.0f, 0.0f, 2000.0f);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WanderTrace), false, Pawn);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams) && Hit.bBlockingHit)
	{
		DirectTarget = Hit.ImpactPoint;
		DirectTimeLeft = FMath::Max(2.0f, Distance / FMath::Max(1.0f, PassiveWalkSpeed) * 1.5f);
		bDirectWalking = true;
	}
}
