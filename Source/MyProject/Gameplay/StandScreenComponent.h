#pragma once

#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "StandScreenComponent.generated.h"

class UMeshComponent;

UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class UStandScreenComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Stand")
	void FlashPurchaseResult(UMeshComponent* ScreenMesh, bool bPurchased);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void AdvanceFlash();

	TWeakObjectPtr<UMeshComponent> Mesh;
	FTimerHandle FlashTimer;
	FVector FlashColor = FVector::ZeroVector;
	FVector FinalTint = FVector::OneVector;
	int32 FlashTransitions = 0;
};
