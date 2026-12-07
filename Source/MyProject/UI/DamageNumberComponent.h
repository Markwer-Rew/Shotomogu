#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DamageNumberComponent.generated.h"

/**
 * Drop this component on any actor that should display floating damage numbers.
 * It listens to the actor's native OnTakeAnyDamage event (AActor::TakeDamage / ApplyDamage).
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UDamageNumberComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDamageNumberComponent();

	/** When false (default) hits for zero damage do not spawn numbers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Text")
	bool bShowForZeroDamage = false;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleAnyDamage(AActor* DamagedActor, float Damage, const class UDamageType* DamageType, class AController* InstigatedBy, AActor* DamageCauser);
};
