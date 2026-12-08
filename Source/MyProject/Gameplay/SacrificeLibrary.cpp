#include "Gameplay/SacrificeLibrary.h"

#include "Gameplay/SacrificeOverloadComponent.h"

void USacrificeLibrary::StartOverload(AActor* Caster, float Duration)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	USacrificeOverloadComponent* OverloadComponent = Caster->FindComponentByClass<USacrificeOverloadComponent>();
	if (!OverloadComponent)
	{
		OverloadComponent = NewObject<USacrificeOverloadComponent>(Caster);
		OverloadComponent->RegisterComponent();
	}

	OverloadComponent->StartOverload(Duration);
}

void USacrificeLibrary::StopOverload(AActor* Caster)
{
	if (!Caster)
	{
		return;
	}

	if (USacrificeOverloadComponent* OverloadComponent = Caster->FindComponentByClass<USacrificeOverloadComponent>())
	{
		OverloadComponent->StopOverload();
	}
}
