#include "Gameplay/HookLibrary.h"

#include "Gameplay/HookPullComponent.h"
#include "Gameplay/HookTargetingComponent.h"

void UHookLibrary::BeginHook(AActor* Caster, TSubclassOf<UGameplayAbility> AbilityClass)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	UHookTargetingComponent* TargetingComponent = Caster->FindComponentByClass<UHookTargetingComponent>();
	if (!TargetingComponent)
	{
		TargetingComponent = NewObject<UHookTargetingComponent>(Caster);
		TargetingComponent->RegisterComponent();
	}

	TargetingComponent->BeginHook(AbilityClass);
}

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
