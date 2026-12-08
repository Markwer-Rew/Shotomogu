#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WanderComponent.generated.h"

class AAIController;
class UCharacterMovementComponent;

/**
 * Gives passive enemies something to walk to. While the AI is in the Passive state
 * it walks slowly between random points (patrol style) and pauses after each leg.
 * Uses the nav mesh when available, otherwise walks to a random floor point directly.
 */
UCLASS(ClassGroup = (AI), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UWanderComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWanderComponent();

	UPROPERTY(EditAnywhere, Category = "Wander")
	float WanderRadius = 1400.0f;

	UPROPERTY(EditAnywhere, Category = "Wander")
	float UpdateInterval = 0.75f;

	UPROPERTY(EditAnywhere, Category = "Wander")
	float IdleSpeedThreshold = 20.0f;

	/** Slow patrol walking speed used while the AI is passive. */
	UPROPERTY(EditAnywhere, Category = "Wander")
	float PassiveWalkSpeed = 170.0f;

	UPROPERTY(EditAnywhere, Category = "Wander")
	FVector2D PauseTimeRange = FVector2D(1.5f, 3.5f);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void StartDirectWalk(APawn* Pawn);
	bool IsPassive(AAIController* AIController) const;

	UCharacterMovementComponent* CachedMovement = nullptr;
	float DefaultWalkSpeed = 0.0f;
	bool bSpeedOverridden = false;

	float CheckTimer = 0.0f;
	float PauseTimeLeft = 0.0f;
	FVector DirectTarget = FVector::ZeroVector;
	float DirectTimeLeft = 0.0f;
	bool bDirectWalking = false;
};
