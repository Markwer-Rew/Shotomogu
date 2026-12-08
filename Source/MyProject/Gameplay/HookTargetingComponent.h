#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HookTargetingComponent.generated.h"

class AHookRopeActor;
class AElectroRingActor;
class UHookPullComponent;
class UGameplayAbility;

/**
 * Hook confirmation flow: shows a rope preview to the point the hook will hit,
 * then pulls the player on LMB and applies the ability cooldown.
 */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UHookTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHookTargetingComponent();

	void BeginHook(TSubclassOf<UGameplayAbility> InAbilityClass);

	UFUNCTION(BlueprintCallable, Category = "Hook")
	void ConfirmHook();

	UFUNCTION(BlueprintCallable, Category = "Hook")
	void CancelHook();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FVector GetHandLocation() const;
	bool UpdateAimPoint(FVector& OutPoint) const;
	void StartPull();
	void CleanupPreview();

	TSubclassOf<UGameplayAbility> AbilityClass;
	FVector TargetPoint = FVector::ZeroVector;
	bool bPreviewing = false;
	bool bWasMouseDown = false;
	bool bPulling = false;
	bool bHasTarget = false;

	TWeakObjectPtr<AHookRopeActor> Rope;
	TWeakObjectPtr<AElectroRingActor> Marker;
	TWeakObjectPtr<class APlayerController> PlayerController;
};
