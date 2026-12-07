#include "UI/CombatTextSubsystem.h"

#include "Engine/World.h"
#include "UI/DamageNumberActor.h"

UCombatTextSubsystem::UCombatTextSubsystem()
{
	DamageNumberClass = ADamageNumberActor::StaticClass();
}

bool UCombatTextSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCombatTextSubsystem::ShowDamage(AActor* Target, float Damage, const FVector& Location)
{
	UWorld* World = GetWorld();
	if (!World || !Target || Damage <= 0.0f)
	{
		return;
	}

	bool bCritical = false;
	if (const float* PreviousDamage = LastDamageByTarget.Find(Target))
	{
		// Critical hit: at least twice as strong as the previous hit on this target.
		bCritical = Damage >= (*PreviousDamage) * 2.0f - 0.01f;
	}
	LastDamageByTarget.Add(Target, Damage);

	// Drop stale entries from dead / destroyed targets.
	if (LastDamageByTarget.Num() > 64)
	{
		for (auto It = LastDamageByTarget.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
	}

	UClass* ClassToSpawn = DamageNumberClass ? DamageNumberClass.Get() : ADamageNumberActor::StaticClass();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Target;

	const FVector Drift(FMath::FRandRange(-35.0f, 35.0f), FMath::FRandRange(-20.0f, 20.0f), 0.0f);

	if (ADamageNumberActor* Number = World->SpawnActor<ADamageNumberActor>(ClassToSpawn, Location, FRotator::ZeroRotator, SpawnParams))
	{
		Number->Init(Damage, bCritical, Drift);
	}
}
