#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ElectroLibrary.generated.h"

/**
 * Blueprint helpers for the ElectroBurst ability.
 */
UCLASS()
class MYPROJECT_API UElectroLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Starts the ElectroBurst targeting: shows the radius around the caster and waits for LMB.
	 * On confirmation it applies radial damage and spawns the electric burst visuals.
	 */
	UFUNCTION(BlueprintCallable, Category = "Electro")
	static void BeginElectroBurst(AActor* Caster, TSubclassOf<class UGameplayAbility> AbilityClass, float Radius = 600.0f, float Damage = 80.0f);
};
