#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CloneVisualActor.generated.h"

class UCanvas;
class UCanvasRenderTarget2D;
class UMaterialInstanceDynamic;
class USceneComponent;
class USkeletalMeshComponent;

/** Translucent Matrix-style clone of the player's mesh. */
UCLASS()
class MYPROJECT_API ACloneVisualActor : public AActor
{
	GENERATED_BODY()

public:
	ACloneVisualActor();

	void Init(USkeletalMeshComponent* SourceMesh);

	/** World location of the clone hand (muzzle) so shots start from the clone. */
	FVector GetMuzzleLocation() const;

protected:
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleCanvasUpdate(UCanvas* Canvas, int32 Width, int32 Height);

private:
	void ApplyMaterial();

	UPROPERTY()
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> CloneMesh;

	UPROPERTY()
	TObjectPtr<UCanvasRenderTarget2D> MatrixTarget;

	TWeakObjectPtr<USkeletalMeshComponent> SourceMeshWeak;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CloneMaterial;

	TArray<float> ColumnHeads;
	TArray<float> ColumnSpeeds;
	float UpdateTimer = 0.0f;
	float StreamTime = 0.0f;
};
