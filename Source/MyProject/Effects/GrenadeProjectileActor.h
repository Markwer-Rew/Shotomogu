#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrenadeProjectileActor.generated.h"

class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;

/** Thrown grenade: ballistic flight, explodes on impact or after the fuse. */
UCLASS()
class MYPROJECT_API AGrenadeProjectileActor : public AActor
{
	GENERATED_BODY()

public:
	AGrenadeProjectileActor();

	void Launch(const FVector& InVelocity, bool bInExplodeOnImpact, float InFuseTime);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void Explode();

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> BallMesh;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> GlowLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BallMaterial;

	FVector Velocity = FVector::ZeroVector;
	float FuseTime = 2.4f;
	float Age = 0.0f;
	bool bExploded = false;
	bool bExplodeOnImpact = true;

	float Damage = 45.0f;
	float BlastRadius = 320.0f;
};
