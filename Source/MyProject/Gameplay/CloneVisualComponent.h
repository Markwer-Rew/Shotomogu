#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CloneVisualComponent.generated.h"

class ACloneVisualActor;
class USceneComponent;
class USkeletalMeshComponent;

/** Spawns and keeps translucent clone copies at the player's clone points. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UCloneVisualComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCloneVisualComponent();

	void BeginClones();
	void StopClones();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void UpdateClones();

	TWeakObjectPtr<USkeletalMeshComponent> SourceMesh;
	TArray<TWeakObjectPtr<USceneComponent>> ClonePoints;
	TArray<TWeakObjectPtr<ACloneVisualActor>> Clones;
	float TimeLeft = 0.0f;
};
