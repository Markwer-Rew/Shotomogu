#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GravitonLibrary.generated.h"

/** Blueprint helpers for the Graviton ability. */
UCLASS()
class MYPROJECT_API UGravitonLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Graviton")
	static void BeginGraviton(AActor* Caster, TSubclassOf<class UGameplayAbility> AbilityClass);
};
