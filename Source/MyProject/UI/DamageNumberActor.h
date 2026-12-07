#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DamageNumberActor.generated.h"

class UCanvas;
class UCanvasRenderTarget2D;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/**
 * Short lived floating damage number: orange digits on a ten pointed star badge.
 * The star and the outlined digits are baked into a single render target and shown
 * on one camera facing quad, so the number can never flicker between layers.
 */
UCLASS()
class MYPROJECT_API ADamageNumberActor : public AActor
{
	GENERATED_BODY()

public:
	ADamageNumberActor();

	void Init(float InDamage, bool bInCritical, const FVector& InDrift);

	UPROPERTY(EditDefaultsOnly, Category = "Damage Number")
	float LifeTime = 1.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage Number")
	float RiseSpeed = 110.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage Number")
	float FadeStartTime = 0.55f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage Number")
	float PopDuration = 0.14f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage Number")
	float NormalWorldSize = 26.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage Number")
	float CriticalWorldSize = 36.0f;

protected:
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION()
	void HandleCanvasUpdate(UCanvas* Canvas, int32 Width, int32 Height);

private:
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Badge;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BadgeMaterial;

	UPROPERTY()
	TObjectPtr<UCanvasRenderTarget2D> CanvasTarget;

	FString DisplayString;
	bool bCritical = false;
	FLinearColor DigitColor = FLinearColor::White;
	FLinearColor OutlineColor = FLinearColor::Black;
	FLinearColor BadgeColor = FLinearColor::White;

	FVector Drift = FVector::ZeroVector;
	float Age = 0.0f;
	float BaseWorldSize = 26.0f;
	float TextPixelHeight = 74.0f;
	float CritLabelPixelHeight = 40.0f;
	float PlaneWidth = 100.0f;
	float PlaneHeight = 100.0f;
};
