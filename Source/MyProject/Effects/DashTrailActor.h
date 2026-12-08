#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DashTrailActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Speed streaks left behind by the dash: thin elongated quads aligned with the
 * dash direction, fading out quickly.
 */
UCLASS()
class MYPROJECT_API ADashTrailActor : public AActor
{
	GENERATED_BODY()

public:
	ADashTrailActor();

	void Init(const FVector& InDirection, float InLifeTime = 0.4f);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildStreaks(const FVector& Direction);

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> StreakMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> StreakMaterial;

	float LifeTime = 0.4f;
	float Age = 0.0f;
};
