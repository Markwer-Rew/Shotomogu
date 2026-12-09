#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TurretEnemy.generated.h"

class ATurretAlertIcon;
class UStaticMeshComponent;

/** Rotating turret enemy with a telegraphed shot and edge-of-screen warning. */
UCLASS()
class MYPROJECT_API ATurretEnemy : public AActor
{
	GENERATED_BODY()

public:
	ATurretEnemy();

	UPROPERTY(EditAnywhere, Category = "Turret")
	float DetectionRange = 3000.0f;

	UPROPERTY(EditAnywhere, Category = "Turret")
	float SweepSpeed = 22.0f;

	UPROPERTY(EditAnywhere, Category = "Turret", meta = (ClampMin = "0.0"))
	float TargetLossDelay = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Turret")
	float TelegraphTime = 1.3f;

	UPROPERTY(EditAnywhere, Category = "Turret")
	float FireInterval = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Turret")
	float Damage = 25.0f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	bool CanSeePlayer(APawn* Player) const;
	void AimAt(APawn* Player, float DeltaSeconds);
	void Sweep(float DeltaSeconds);
	void Fire(APawn* Player);
	void ShowWarningIcons(APawn* Player);
	void UpdateWarningIcons(APawn* Player);
	void HideWarningIcons();
	FVector GetMuzzleLocation() const;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> GunMesh;

	UPROPERTY()
	TObjectPtr<ATurretAlertIcon> AboveIcon;

	UPROPERTY()
	TObjectPtr<ATurretAlertIcon> ScreenIcon;

	FRotator BaseGunRotation = FRotator::ZeroRotator;
	float TargetLockTimeLeft = 0.0f;
	float WarningTimer = 0.0f;
	float CooldownTimer = 0.0f;
	bool bWarning = false;
};
