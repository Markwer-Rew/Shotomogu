#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TeleportLibrary.generated.h"

/** Blueprint helpers for the Teleport ability. */
UCLASS()
class MYPROJECT_API UTeleportLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Teleport")
	static void BeginTeleport(AActor* Caster, TSubclassOf<class UGameplayAbility> AbilityClass);
};
