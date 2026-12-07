#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LightningBeamActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Short lived blue energy lightning bolt between two points.
 * The bolt is a camera-facing procedural ribbon that re-jitters every frame,
 * so it reads as crackling energy.
 */
UCLASS()
class MYPROJECT_API ALightningBeamActor : public AActor
{
	GENERATED_BODY()

public:
	ALightningBeamActor();

	void Init(const FVector& InStart, const FVector& InEnd, const FVector& InViewLocation);

	UPROPERTY(EditDefaultsOnly, Category = "Lightning")
	float LifeTime = 0.22f;

	UPROPERTY(EditDefaultsOnly, Category = "Lightning")
	float OuterWidth = 9.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Lightning")
	float CoreWidth = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Lightning")
	int32 NumPoints = 12;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void RebuildMesh();

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> OuterMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CoreMaterial;

	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	FVector ViewLocation = FVector::ZeroVector;
	float Age = 0.0f;
};
