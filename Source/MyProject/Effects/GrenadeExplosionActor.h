#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrenadeExplosionActor.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/** Expanding fiery blast sphere (bright core + orange shell). */
UCLASS()
class MYPROJECT_API AGrenadeExplosionActor : public AActor
{
	GENERATED_BODY()

public:
	AGrenadeExplosionActor();

	void Init(float InRadius, float InLifeTime);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	static void BuildSphere(UProceduralMeshComponent* TargetMesh, int32 Section, float SphereRadius);

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CoreMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> OuterMaterial;

	float Radius = 320.0f;
	float LifeTime = 0.55f;
	float Age = 0.0f;
};
