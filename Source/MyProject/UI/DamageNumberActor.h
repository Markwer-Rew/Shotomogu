#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DamageNumberActor.generated.h"

class UTextRenderComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Short lived floating damage number: orange digits on a ten pointed star badge.
 * Rises, pops in, fades out and destroys itself.
 * Critical hits are bigger and prefixed with "CRIT".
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

private:
	UPROPERTY()
	TObjectPtr<UTextRenderComponent> FillText;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> OutlineText;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Badge;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BadgeMaterial;

	float Damage = 0.0f;
	bool bCritical = false;
	FVector Drift = FVector::ZeroVector;
	float Age = 0.0f;
	float BaseWorldSize = 26.0f;
	float BadgeWorldSize = 0.0f;
};
