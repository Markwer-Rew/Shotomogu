#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BossFacePlayerComponent.generated.h"

/** Rotates the whole boss actor toward the player. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UBossFacePlayerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBossFacePlayerComponent();

	UPROPERTY(EditAnywhere, Category = "Facing")
	float RotationSpeed = 90.0f;

	UPROPERTY(EditAnywhere, Category = "Facing")
	float MaxDistance = 4000.0f;

	/** Compensates for the boss mesh facing left of the actor forward axis. */
	UPROPERTY(EditAnywhere, Category = "Facing")
	float FacingYawOffset = -90.0f;

	UFUNCTION(BlueprintPure, Category = "Facing")
	bool IsFacingPlayer() const { return bFacingPlayer; }

	UFUNCTION(BlueprintPure, Category = "Facing")
	float GetYawError() const { return YawError; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool bFacingPlayer = false;
	float YawError = 0.0f;
};
