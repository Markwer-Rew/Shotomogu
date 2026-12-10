#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SubclassOf.h"
#include "PlayerProgressSubsystem.generated.h"

class ACharacterBase;
class UGameplayAbility;

/** Keeps money, ability slots and stand upgrades alive across level transitions. */
UCLASS()
class MYPROJECT_API UPlayerProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UPlayerProgressSubsystem* Get(const UObject* WorldContextObject);

	bool HasSavedProgress() const { return bHasSavedProgress; }

	void CaptureFromPlayer(ACharacterBase* Player);
	void ApplyToPlayer(ACharacterBase* Player);

private:
	UPROPERTY()
	bool bHasSavedProgress = false;

	UPROPERTY()
	int32 Coins = 0;

	UPROPERTY()
	int32 StandPrice = 0;

	UPROPERTY()
	TArray<TSubclassOf<UGameplayAbility>> SlotAbilities;

	UPROPERTY()
	TArray<int32> StandPercents;
};
