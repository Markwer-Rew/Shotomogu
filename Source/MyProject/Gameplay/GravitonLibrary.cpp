#include "Gameplay/GravitonLibrary.h"

#include "Gameplay/GravitonTargetingComponent.h"

void UGravitonLibrary::BeginGraviton(AActor* Caster, TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	UGravitonTargetingComponent* TargetingComponent = Caster->FindComponentByClass<UGravitonTargetingComponent>();
	if (!TargetingComponent)
	{
		TargetingComponent = NewObject<UGravitonTargetingComponent>(Caster);
		TargetingComponent->RegisterComponent();
	}

	TargetingComponent->BeginGraviton(AbilityClass);
}
