#include "Gameplay/ElectroLibrary.h"

#include "Gameplay/ElectroTargetingComponent.h"

void UElectroLibrary::BeginElectroBurst(AActor* Caster, TSubclassOf<UGameplayAbility> AbilityClass, float Radius, float Damage)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	UElectroTargetingComponent* TargetingComponent = Caster->FindComponentByClass<UElectroTargetingComponent>();
	if (!TargetingComponent)
	{
		TargetingComponent = NewObject<UElectroTargetingComponent>(Caster);
		TargetingComponent->RegisterComponent();
	}

	TargetingComponent->BeginTargeting(Radius, Damage, AbilityClass);
}
