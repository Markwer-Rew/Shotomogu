#include "Gameplay/CharacterAbilitySystemComponent.h"

#include "CharacterBase.h"
#include "GameplayEffect.h"

FActiveGameplayEffectHandle UCharacterAbilitySystemComponent::ApplyGameplayEffectSpecToSelf(
	const FGameplayEffectSpec& Spec, FPredictionKey PredictionKey)
{
	static const FGameplayTag CooldownTag = FGameplayTag::RequestGameplayTag(TEXT("Cooldown"));
	const ACharacterBase* Character = Cast<ACharacterBase>(GetAvatarActor());
	if (Character && Character->GetStandUpgradePercent(EStandUpgrade::CooldownReduction) > 0 &&
		Spec.Def && Spec.GetDuration() > 0.0f && Spec.Def->GetGrantedTags().HasTag(CooldownTag))
	{
		FGameplayEffectSpec AdjustedSpec(Spec);
		AdjustedSpec.SetDuration(Character->ScaleAbilityCooldown(Spec.GetDuration()), true);
		return Super::ApplyGameplayEffectSpecToSelf(AdjustedSpec, PredictionKey);
	}

	return Super::ApplyGameplayEffectSpecToSelf(Spec, PredictionKey);
}
