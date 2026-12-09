#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ElectroRingActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Flat electric ring used both as an ability radius indicator and as the
 * expanding shockwave of the ElectroBurst ability.
 */
UCLASS()
class MYPROJECT_API AElectroRingActor : public AActor
{
	GENERATED_BODY()

public:
	AElectroRingActor();

	void Init(float InRadius, float InLifeTime, bool bInExpand, const FLinearColor& InColor);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildRing();

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> RingMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	float Radius = 600.0f;
	float LifeTime = 0.5f;
	float Age = 0.0f;
	bool bExpand = false;
	bool bPulse = false;
	FLinearColor Color = FLinearColor(0.1f, 0.6f, 4.0f, 0.8f);
};
