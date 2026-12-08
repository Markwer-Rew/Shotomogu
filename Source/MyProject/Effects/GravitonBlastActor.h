#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GravitonBlastActor.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/** Violet particle burst plus a reliable gravity slow field for enemies. */
UCLASS()
class MYPROJECT_API AGravitonBlastActor : public AActor
{
	GENERATED_BODY()

public:
	AGravitonBlastActor();

	void Init(float InRadius, float InLifeTime, float InStartDelay = 0.0f);

	/** Follow the projectile so the burst happens at the real impact point. */
	void SetTargetActor(AActor* InTarget);

protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FParticle
	{
		FVector Direction = FVector::UpVector;
		float Speed = 220.0f;
		float Size = 9.0f;
	};

	struct FSlowEntry
	{
		TWeakObjectPtr<APawn> Pawn;
		float OriginalSpeed = 600.0f;
		float OriginalDilation = 1.0f;
	};

	void RebuildParticles();
	void ApplyField();
	void RestoreField();
	void HideTargetVisuals();

	UFUNCTION()
	void HandleTargetHit(AActor* SelfActor, AActor* OtherActor, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> Material;

	TArray<FParticle> Particles;
	TArray<FSlowEntry> SlowEntries;

	TWeakObjectPtr<AActor> FollowTarget;
	TWeakObjectPtr<USceneComponent> FollowComponent;

	FVector ViewLocation = FVector::ZeroVector;
	float Radius = 260.0f;
	float LifeTime = 0.8f;
	float StartDelay = 0.0f;
	float SlowDuration = 3.0f;
	float TimeAccum = 0.0f;
	float Age = 0.0f;
	bool bBurstStarted = false;
	bool bFieldApplied = false;
	bool bFieldRestored = false;
	bool bVisualHidden = false;
	bool bTargetHidden = false;
};
