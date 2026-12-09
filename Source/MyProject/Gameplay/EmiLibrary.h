#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EmiLibrary.generated.h"

/** Blueprint helpers for the Emi ability. */
UCLASS()
class MYPROJECT_API UEmiLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Emi")
	static void BeginEmi(AActor* Caster, TSubclassOf<class UGameplayAbility> AbilityClass);
};
