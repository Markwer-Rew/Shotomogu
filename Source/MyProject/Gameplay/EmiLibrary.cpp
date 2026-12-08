#include "Gameplay/EmiLibrary.h"

#include "Gameplay/EmiTargetingComponent.h"

void UEmiLibrary::BeginEmi(AActor* Caster, TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	UEmiTargetingComponent* TargetingComponent = Caster->FindComponentByClass<UEmiTargetingComponent>();
	if (!TargetingComponent)
	{
		TargetingComponent = NewObject<UEmiTargetingComponent>(Caster);
		TargetingComponent->RegisterComponent();
	}

	TargetingComponent->BeginEmi(AbilityClass);
}
