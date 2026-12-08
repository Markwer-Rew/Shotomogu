#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HookPullComponent.generated.h"

/**
 * Pulls the owning actor towards a destination point, frame by frame, until it
 * actually reaches the point (or gets blocked / times out). Used by GA_Hook.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UHookPullComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHookPullComponent();

	void StartPull(const FVector& InTarget, float InSpeed, float InStopDistance, float InMaxDuration);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void FinishPull();
	void SetInputLocked(bool bLocked);

	FVector Target = FVector::ZeroVector;
	float Speed = 3200.0f;
	float StopDistance = 60.0f;
	float MaxDuration = 4.0f;
	float Elapsed = 0.0f;
	bool bPulling = false;
	int32 StuckTicks = 0;
	TWeakObjectPtr<class APlayerController> LockedController;
};
