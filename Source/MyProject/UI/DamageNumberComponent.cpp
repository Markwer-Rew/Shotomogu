#include "UI/DamageNumberComponent.h"

#include "GameFramework/Controller.h"
#include "GameFramework/DamageType.h"
#include "UI/CombatTextLibrary.h"

UDamageNumberComponent::UDamageNumberComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDamageNumberComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UDamageNumberComponent::HandleAnyDamage);
	}
}

void UDamageNumberComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.RemoveDynamic(this, &UDamageNumberComponent::HandleAnyDamage);
	}

	Super::EndPlay(EndPlayReason);
}

void UDamageNumberComponent::HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (Damage <= 0.0f && !bShowForZeroDamage)
	{
		return;
	}

	UCombatTextLibrary::ShowDamageNumber(DamagedActor, Damage);
}
