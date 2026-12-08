#include "Gameplay/DashLibrary.h"

#include "Effects/DashTrailActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

void UDashLibrary::SpawnDashTrail(AActor* Caster)
{
	if (!Caster || !Caster->GetWorld())
	{
		return;
	}

	FVector Direction = Caster->GetVelocity();
	if (Direction.IsNearlyZero())
	{
		Direction = Caster->GetActorForwardVector();
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Caster;

	if (ADashTrailActor* Trail = Caster->GetWorld()->SpawnActor<ADashTrailActor>(ADashTrailActor::StaticClass(), Caster->GetActorLocation(), Direction.Rotation(), SpawnParams))
	{
		Trail->Init(Direction, 0.4f);
	}
}
