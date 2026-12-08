#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GrenadeArcPreviewActor.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/** Dotted ballistic arc plus a landing ring, shown while aiming the grenade. */
UCLASS()
class MYPROJECT_API AGrenadeArcPreviewActor : public AActor
{
	GENERATED_BODY()

public:
	AGrenadeArcPreviewActor();

	void UpdateArc(const TArray<FVector>& Points, const FVector& ViewLocation);

private:
	void BuildMesh(const TArray<FVector>& Points, const FVector& ViewLocation);

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;
};
