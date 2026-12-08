#include "Gameplay/GranadeLibrary.h"

#include "Gameplay/GranadeTargetingComponent.h"

void UGranadeLibrary::BeginGranade(AActor* Caster, TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	UGranadeTargetingComponent* TargetingComponent = Caster->FindComponentByClass<UGranadeTargetingComponent>();
	if (!TargetingComponent)
	{
		TargetingComponent = NewObject<UGranadeTargetingComponent>(Caster);
		TargetingComponent->RegisterComponent();
	}

	TargetingComponent->BeginGranade(AbilityClass);
}
