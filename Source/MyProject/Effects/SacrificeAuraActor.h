#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SacrificeAuraActor.generated.h"

class UProceduralMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class USkeletalMeshComponent;

/**
 * Fiery "Spartan rage" look for Sacrifice: small flames licking the forearms
 * and hands, embers and a fiery ring on the ground.
 */
UCLASS()
class MYPROJECT_API ASacrificeAuraActor : public AActor
{
	GENERATED_BODY()

public:
	ASacrificeAuraActor();

	void Init(AActor* InFollowTarget, float InDuration);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FFlameState
	{
		int32 ArmIndex = 0;
		float AlongArm = 0.4f;
		float AroundAngle = 0.0f;
		float AroundRadius = 6.0f;
		float Age = 0.0f;
		float Life = 0.5f;
		float Size = 9.0f;
		float Rise = 30.0f;
		float Phase = 0.0f;
	};

	void BuildRing();
	void InitFlames();
	void ResolveArmBones();
	void RespawnFlame(FFlameState& Flame, int32 Kind);
	FVector GetFlamePosition(const FFlameState& Flame) const;
	void RebuildFlames();

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> GroundRing;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> AuraLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> FlameMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FlameMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CoreFlameMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> EmberMaterial;

	TArray<FFlameState> Flames;
	TArray<FFlameState> Cores;
	TArray<FFlameState> Embers;

	TWeakObjectPtr<USkeletalMeshComponent> TargetMesh;
	TWeakObjectPtr<AActor> FollowTarget;
	FName LowerArmBones[2];
	FName HandBones[2];
	bool bBonesResolved = false;
	FVector CameraLocation = FVector::ZeroVector;

	float Duration = 10.0f;
	float Age = 0.0f;
};
