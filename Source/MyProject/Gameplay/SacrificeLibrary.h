#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SacrificeLibrary.generated.h"

/** Blueprint helpers for the Sacrifice overload visual. */
UCLASS()
class MYPROJECT_API USacrificeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Sacrifice")
	static void StartOverload(AActor* Caster, float Duration = 10.0f);

	UFUNCTION(BlueprintCallable, Category = "Sacrifice")
	static void StopOverload(AActor* Caster);
};
