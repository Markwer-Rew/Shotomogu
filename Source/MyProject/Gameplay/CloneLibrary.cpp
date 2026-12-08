#include "Gameplay/CloneLibrary.h"

#include "Gameplay/CloneVisualComponent.h"

void UCloneLibrary::StartClones(AActor* Caster)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	UCloneVisualComponent* CloneComponent = Caster->FindComponentByClass<UCloneVisualComponent>();
	if (!CloneComponent)
	{
		CloneComponent = NewObject<UCloneVisualComponent>(Caster);
		CloneComponent->RegisterComponent();
	}

	CloneComponent->BeginClones();
}

void UCloneLibrary::StopClones(AActor* Caster)
{
	if (!Caster)
	{
		return;
	}

	if (UCloneVisualComponent* CloneComponent = Caster->FindComponentByClass<UCloneVisualComponent>())
	{
		CloneComponent->StopClones();
	}
}
