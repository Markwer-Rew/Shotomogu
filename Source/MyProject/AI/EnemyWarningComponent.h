#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnemyWarningComponent.generated.h"

class ATurretAlertIcon;
class APawn;

/** Shows a one-shot "!" warning for the enemy that is attacking right now. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UEnemyWarningComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyWarningComponent();

	/** Starts the warning for Duration seconds (called right before the shot). */
	void StartWarning(float Duration);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void UpdateIcons(APawn* Player);
	void HideIcons();

	UPROPERTY()
	TObjectPtr<ATurretAlertIcon> AboveIcon;

	UPROPERTY()
	TObjectPtr<ATurretAlertIcon> ScreenIcon;

	float WarningTimeLeft = 0.0f;
};
