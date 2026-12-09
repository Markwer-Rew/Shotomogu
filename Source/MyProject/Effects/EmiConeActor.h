#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EmiConeActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/** Ground cone showing the Emi ability area. */
UCLASS()
class MYPROJECT_API AEmiConeActor : public AActor
{
	GENERATED_BODY()

public:
	AEmiConeActor();

	void Init(float InRadius, float InHalfAngleDegrees);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> ConeMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ConeMaterial;

	float Radius = 600.0f;
	float HalfAngle = 28.0f;
	float Age = 0.0f;
};
