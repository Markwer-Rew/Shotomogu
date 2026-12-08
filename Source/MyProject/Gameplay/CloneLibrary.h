#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CloneLibrary.generated.h"

/** Blueprint helpers for the Clones visuals. */
UCLASS()
class MYPROJECT_API UCloneLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Clones")
	static void StartClones(AActor* Caster);

	UFUNCTION(BlueprintCallable, Category = "Clones")
	static void StopClones(AActor* Caster);
};
