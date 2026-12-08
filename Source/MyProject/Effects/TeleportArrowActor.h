#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TeleportArrowActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/** Downward arrow + ring marker showing the teleport destination. */
UCLASS()
class MYPROJECT_API ATeleportArrowActor : public AActor
{
	GENERATED_BODY()

public:
	ATeleportArrowActor();

	void Init();

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildMarker();

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> MarkerMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MarkerMaterial;

	float Age = 0.0f;
};
