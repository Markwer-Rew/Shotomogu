#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EnemyWarningLibrary.generated.h"

/** Starts the attack "!" warning on an enemy. */
UCLASS()
class MYPROJECT_API UEnemyWarningLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "AI")
	static void ShowAttackWarning(AActor* Enemy, float Duration = 0.8f);
};
