#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DashLibrary.generated.h"

/** Blueprint helpers for the Dash ability visual. */
UCLASS()
class MYPROJECT_API UDashLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Spawns the dash speed streaks behind the caster. */
	UFUNCTION(BlueprintCallable, Category = "Dash")
	static void SpawnDashTrail(AActor* Caster);
};
