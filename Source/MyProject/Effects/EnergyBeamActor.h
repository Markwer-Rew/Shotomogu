#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnergyBeamActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/** Wide Dragon-Ball style energy stream: bright core, soft blue glow, wobbling flow. */
UCLASS()
class MYPROJECT_API AEnergyBeamActor : public AActor
{
	GENERATED_BODY()

public:
	AEnergyBeamActor();

	void Init(const FVector& InStart, const FVector& InDirection, float InLength);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void Rebuild();

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> BeamMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CoreMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> HaloMaterial;

	FVector StartPoint = FVector::ZeroVector;
	FVector BeamDirection = FVector::ForwardVector;
	float BeamLength = 600.0f;
	float LifeTime = 0.42f;
	float Age = 0.0f;
};
