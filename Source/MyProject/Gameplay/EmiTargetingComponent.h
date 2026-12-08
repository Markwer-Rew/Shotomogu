#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EmiTargetingComponent.generated.h"

class AEmiConeActor;
class UGameplayAbility;

/** Cone preview + confirmation for the Emi ability, with a beam burst on use. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UEmiTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEmiTargetingComponent();

	void BeginEmi(TSubclassOf<UGameplayAbility> InAbilityClass);

	UFUNCTION(BlueprintCallable, Category = "Emi")
	void ConfirmEmi();

	UFUNCTION(BlueprintCallable, Category = "Emi")
	void CancelEmi();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ExecuteEmi();
	float GetAimYaw() const;

	TSubclassOf<UGameplayAbility> AbilityClass;
	float Radius = 600.0f;
	float HalfAngle = 15.0f;
	float Damage = 10.0f;
	bool bTargeting = false;
	bool bWasMouseDown = false;

	TWeakObjectPtr<AEmiConeActor> Cone;
	TWeakObjectPtr<class APlayerController> PlayerController;
};
