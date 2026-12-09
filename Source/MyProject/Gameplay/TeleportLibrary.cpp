#include "Gameplay/TeleportLibrary.h"

#include "Gameplay/TeleportTargetingComponent.h"

void UTeleportLibrary::BeginTeleport(AActor* Caster, TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	UTeleportTargetingComponent* TargetingComponent = Caster->FindComponentByClass<UTeleportTargetingComponent>();
	if (!TargetingComponent)
	{
		TargetingComponent = NewObject<UTeleportTargetingComponent>(Caster);
		TargetingComponent->RegisterComponent();
	}

	TargetingComponent->BeginTeleport(AbilityClass);
}
