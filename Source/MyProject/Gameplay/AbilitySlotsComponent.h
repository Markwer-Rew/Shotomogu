#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayAbilitySpec.h"
#include "AbilitySlotsComponent.generated.h"

class UGameplayAbility;
class UAbilitySystemComponent;

/** Four ability slots (keys 1-4) with replace semantics. */
UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UAbilitySlotsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAbilitySlotsComponent();

	void AssignAbility(int32 SlotIndex, TSubclassOf<UGameplayAbility> AbilityClass);
	TArray<FGameplayAbilitySpecHandle> GetSlotHandles() const;

private:
	UAbilitySystemComponent* GetAbilitySystem() const;
	void RemoveFromPool(TSubclassOf<UGameplayAbility> AbilityClass);

	UPROPERTY()
	TArray<TSubclassOf<UGameplayAbility>> SlotAbilities;

	TArray<FGameplayAbilitySpecHandle> SlotHandles;
};
