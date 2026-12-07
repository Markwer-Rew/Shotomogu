#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CombatTextLibrary.generated.h"

/**
 * Blueprint helpers to pop floating damage numbers.
 * Can be called from any ability, projectile or damage handler.
 */
UCLASS()
class MYPROJECT_API UCombatTextLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Shows a damage number above the damaged actor. */
	UFUNCTION(BlueprintCallable, Category = "Combat Text")
	static void ShowDamageNumber(AActor* DamagedActor, float Damage);

	/** Shows a damage number at an explicit world location (e.g. the hit point). */
	UFUNCTION(BlueprintCallable, Category = "Combat Text")
	static void ShowDamageNumberAt(AActor* DamagedActor, float Damage, FVector WorldLocation);
};
