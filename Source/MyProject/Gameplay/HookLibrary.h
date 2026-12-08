#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "HookLibrary.generated.h"

/**
 * Gameplay helpers for the hook ability.
 */
UCLASS()
class MYPROJECT_API UHookLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Starts the hook confirmation: shows the rope preview and pulls on LMB. */
	UFUNCTION(BlueprintCallable, Category = "Hook")
	static void BeginHook(AActor* Caster, TSubclassOf<class UGameplayAbility> AbilityClass);

	/** Pulls the actor to the destination point and stops exactly when it gets there. */
	UFUNCTION(BlueprintCallable, Category = "Hook")
	static void PullTo(AActor* Actor, FVector Destination, float Speed = 3200.0f, float StopDistance = 60.0f, float MaxDuration = 4.0f);
};
