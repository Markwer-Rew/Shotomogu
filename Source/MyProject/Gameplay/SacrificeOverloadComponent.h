#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SacrificeOverloadComponent.generated.h"

class ASacrificeAuraActor;

/** Keeps the red overload aura alive while Sacrifice is active. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API USacrificeOverloadComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USacrificeOverloadComponent();

	void StartOverload(float InDuration);
	void StopOverload();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TWeakObjectPtr<ASacrificeAuraActor> Aura;
	float TimeLeft = 0.0f;
};
