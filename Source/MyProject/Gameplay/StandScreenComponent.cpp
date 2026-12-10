#include "Gameplay/StandScreenComponent.h"

#include "Components/MeshComponent.h"
#include "Engine/World.h"

namespace
{
	const FName ScreenTintParameter(TEXT("PurchaseScreenTint"));
	constexpr float FlashInterval = 0.18f;
	constexpr int32 FlashCount = 3;
}

void UStandScreenComponent::FlashPurchaseResult(UMeshComponent* ScreenMesh, bool bPurchased)
{
	UWorld* World = GetWorld();
	if (!ScreenMesh || !World)
	{
		return;
	}

	Mesh = ScreenMesh;
	FlashTransitions = 0;
	FlashColor = bPurchased ? FVector(0.04, 6.0, 0.12) : FVector(7.0, 0.025, 0.025);
	FinalTint = bPurchased ? FVector::ZeroVector : FVector::OneVector;
	ScreenMesh->SetVectorParameterValueOnMaterials(ScreenTintParameter, FlashColor);
	World->GetTimerManager().SetTimer(FlashTimer, this, &UStandScreenComponent::AdvanceFlash, FlashInterval, true);
}

void UStandScreenComponent::AdvanceFlash()
{
	UMeshComponent* ScreenMesh = Mesh.Get();
	++FlashTransitions;
	if (!ScreenMesh || FlashTransitions >= FlashCount * 2 - 1)
	{
		GetWorld()->GetTimerManager().ClearTimer(FlashTimer);
		if (ScreenMesh)
		{
			ScreenMesh->SetVectorParameterValueOnMaterials(ScreenTintParameter, FinalTint);
		}
		return;
	}

	const bool bLit = FlashTransitions % 2 == 0;
	ScreenMesh->SetVectorParameterValueOnMaterials(ScreenTintParameter, bLit ? FlashColor : FVector::ZeroVector);
}

void UStandScreenComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FlashTimer);
	}
	Super::EndPlay(EndPlayReason);
}
