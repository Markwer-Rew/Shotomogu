#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SacrificeAuraActor.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/**
 * Red overload aura shown on the player while Sacrifice is active.
 * Follows the player, pulses and fades out on its own.
 */
UCLASS()
class MYPROJECT_API ASacrificeAuraActor : public AActor
{
	GENERATED_BODY()

public:
	ASacrificeAuraActor();

	void Init(AActor* InFollowTarget, float InDuration);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildRing();

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> AuraSphere;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> GroundRing;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> AuraLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SphereMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	TWeakObjectPtr<AActor> FollowTarget;
	float Duration = 10.0f;
	float Age = 0.0f;
};
