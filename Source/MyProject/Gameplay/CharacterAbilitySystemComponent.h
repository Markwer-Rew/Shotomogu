#pragma once

#include "AbilitySystemComponent.h"
#include "CharacterAbilitySystemComponent.generated.h"

UCLASS()
class UCharacterAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	virtual FActiveGameplayEffectHandle ApplyGameplayEffectSpecToSelf(
		const FGameplayEffectSpec& Spec, FPredictionKey PredictionKey = FPredictionKey()) override;
};
