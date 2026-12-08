#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ElectroTargetingComponent.generated.h"

class AElectroRingActor;
class APlayerController;

/**
 * Shows the ElectroBurst radius around the caster and waits for LMB to confirm.
 * On confirm it applies the radial damage and spawns the burst visuals.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UElectroTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UElectroTargetingComponent();

	void BeginTargeting(float InRadius, float InDamage, TSubclassOf<class UGameplayAbility> InAbilityClass);

	UFUNCTION(BlueprintCallable, Category = "Electro")
	void ConfirmTargeting();

	UFUNCTION(BlueprintCallable, Category = "Electro")
	void CancelTargeting();

	UFUNCTION(BlueprintPure, Category = "Electro")
	bool IsTargeting() const { return bTargeting; }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ExecuteBurst();
	void Cleanup();

	float Radius = 600.0f;
	float Damage = 80.0f;
	TSubclassOf<class UGameplayAbility> AbilityClass;
	bool bTargeting = false;
	bool bWasMouseDown = false;

	TWeakObjectPtr<AElectroRingActor> Indicator;
	TWeakObjectPtr<APlayerController> PlayerController;
};
