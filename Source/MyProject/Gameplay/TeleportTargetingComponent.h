#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TeleportTargetingComponent.generated.h"

class ATeleportArrowActor;
class UGameplayAbility;

/** Shows a destination arrow and teleports the player on LMB confirmation. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UTeleportTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTeleportTargetingComponent();

	void BeginTeleport(TSubclassOf<UGameplayAbility> InAbilityClass);

	UFUNCTION(BlueprintCallable, Category = "Teleport")
	void ConfirmTeleport();

	UFUNCTION(BlueprintCallable, Category = "Teleport")
	void CancelTeleport();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool UpdateAimPoint(FVector& OutPoint) const;
	void ApplyCooldown();

	TSubclassOf<UGameplayAbility> AbilityClass;
	FVector AimPoint = FVector::ZeroVector;
	bool bAiming = false;
	bool bWasMouseDown = false;
	bool bHasAim = false;

	TWeakObjectPtr<ATeleportArrowActor> Marker;
	TWeakObjectPtr<class APlayerController> PlayerController;
};
