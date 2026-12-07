#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EffectLibrary.generated.h"

/**
 * Blueprint helpers for gameplay visual effects.
 */
UCLASS()
class MYPROJECT_API UEffectLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Spawns a blue energy lightning bolt from the shooter to the line trace hit point.
	 * Falls back to the trace end point when nothing was hit.
	 */
	UFUNCTION(BlueprintCallable, Category = "Effects", meta = (WorldContext = "WorldContextObject"))
	static void SpawnLightningBeam(UObject* WorldContextObject, AActor* SourceActor, FVector TraceStart, FVector TraceEnd, bool bHit, FVector HitLocation);
};
