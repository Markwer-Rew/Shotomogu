#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GranadeLibrary.generated.h"

/** Blueprint helpers for the Grenade ability. */
UCLASS()
class MYPROJECT_API UGranadeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Granade")
	static void BeginGranade(AActor* Caster, TSubclassOf<class UGameplayAbility> AbilityClass);
};
