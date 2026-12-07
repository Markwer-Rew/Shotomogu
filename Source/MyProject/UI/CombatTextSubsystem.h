#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CombatTextSubsystem.generated.h"

class ADamageNumberActor;

/**
 * Spawns floating damage numbers and keeps per-target hit history to detect critical hits
 * (a hit that deals at least twice the damage of the previous hit on the same target).
 */
UCLASS()
class MYPROJECT_API UCombatTextSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UCombatTextSubsystem();

	void ShowDamage(AActor* Target, float Damage, const FVector& Location);

	UPROPERTY(EditAnywhere, Category = "Combat Text")
	TSubclassOf<ADamageNumberActor> DamageNumberClass;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TMap<TWeakObjectPtr<AActor>, float> LastDamageByTarget;
};
