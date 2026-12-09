#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HookRopeActor.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

/** Thin energy rope between the player hand and the hook target. */
UCLASS()
class MYPROJECT_API AHookRopeActor : public AActor
{
	GENERATED_BODY()

public:
	AHookRopeActor();

	void SetPoints(const FVector& Start, const FVector& End);
	void SetTint(const FLinearColor& Tint);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> RopeMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RopeMaterial;

	FVector StartPoint = FVector::ZeroVector;
	FVector EndPoint = FVector::ZeroVector;
	float Age = 0.0f;
};
