#include "Gameplay/HookLibrary.h"

#include "Gameplay/HookPullComponent.h"

void UHookLibrary::PullTo(AActor* Actor, FVector Destination, float Speed, float StopDistance, float MaxDuration)
{
	if (!Actor || !Actor->GetWorld())
	{
		return;
	}

	UHookPullComponent* PullComponent = Actor->FindComponentByClass<UHookPullComponent>();
	if (!PullComponent)
	{
		PullComponent = NewObject<UHookPullComponent>(Actor);
		PullComponent->RegisterComponent();
	}

	PullComponent->StartPull(Destination, Speed, StopDistance, MaxDuration);
}
