#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GravitonTargetingComponent.generated.h"

class AGrenadeArcPreviewActor;
class APlayerController;
class UGameplayAbility;

/** Aim a Graviton throw with a visible arc, then launch it on LMB. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UGravitonTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UGravitonTargetingComponent();

	void BeginGraviton(TSubclassOf<UGameplayAbility> InAbilityClass);

	UFUNCTION(BlueprintCallable, Category = "Graviton")
	void ConfirmGraviton();

	UFUNCTION(BlueprintCallable, Category = "Graviton")
	void CancelGraviton();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool UpdateAimPoint(FVector& OutPoint) const;
	FVector GetThrowStart() const;
	bool ComputeLaunchVelocity(const FVector& From, const FVector& To, FVector& OutVelocity, float& OutFlightTime) const;
	void RefreshPreview(const FVector& ViewLocation);
	void ApplyCooldown();

	TSubclassOf<UGameplayAbility> AbilityClass;
	FVector AimPoint = FVector::ZeroVector;
	FVector ThrowStart = FVector::ZeroVector;
	FVector LaunchVelocity = FVector::ZeroVector;
	float FlightTime = 0.0f;
	bool bAiming = false;
	bool bWasMouseDown = false;
	bool bHasAim = false;

	TWeakObjectPtr<AGrenadeArcPreviewActor> Preview;
	TWeakObjectPtr<APlayerController> PlayerController;
};
