#include "Gameplay/SacrificeOverloadComponent.h"

#include "Effects/SacrificeAuraActor.h"
#include "Engine/World.h"

USacrificeOverloadComponent::USacrificeOverloadComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

void USacrificeOverloadComponent::StartOverload(float InDuration)
{
	StopOverload();

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	TimeLeft = FMath::Max(0.1f, InDuration);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Owner;
	if (ASacrificeAuraActor* NewAura = World->SpawnActor<ASacrificeAuraActor>(ASacrificeAuraActor::StaticClass(), Owner->GetActorLocation(), FRotator::ZeroRotator, SpawnParams))
	{
		NewAura->Init(Owner, TimeLeft);
		Aura = NewAura;
	}
}

void USacrificeOverloadComponent::StopOverload()
{
	if (ASacrificeAuraActor* Existing = Aura.Get())
	{
		Existing->Destroy();
	}
	Aura = nullptr;
	TimeLeft = 0.0f;
}

void USacrificeOverloadComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (TimeLeft <= 0.0f)
	{
		return;
	}

	TimeLeft -= DeltaTime;
	if (TimeLeft <= 0.0f)
	{
		StopOverload();
	}
}

void USacrificeOverloadComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopOverload();
	Super::EndPlay(EndPlayReason);
}
