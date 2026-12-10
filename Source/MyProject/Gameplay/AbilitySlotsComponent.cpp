#include "Gameplay/AbilitySlotsComponent.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"

UAbilitySlotsComponent::UAbilitySlotsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SlotAbilities.SetNum(4);
	SlotHandles.SetNum(4);
}

UAbilitySystemComponent* UAbilitySlotsComponent::GetAbilitySystem() const
{
	if (AActor* Owner = GetOwner())
	{
		if (IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(Owner))
		{
			return Interface->GetAbilitySystemComponent();
		}
	}
	return nullptr;
}

TArray<FGameplayAbilitySpecHandle> UAbilitySlotsComponent::GetSlotHandles() const
{
	TArray<FGameplayAbilitySpecHandle> Result = SlotHandles;
	Result.SetNum(4);
	return Result;
}

TArray<TSubclassOf<UGameplayAbility>> UAbilitySlotsComponent::GetSlotAbilities() const
{
	TArray<TSubclassOf<UGameplayAbility>> Result = SlotAbilities;
	Result.SetNum(4);
	return Result;
}

void UAbilitySlotsComponent::RestoreSlots(const TArray<TSubclassOf<UGameplayAbility>>& Abilities)
{
	UAbilitySystemComponent* AbilitySystem = GetAbilitySystem();
	AActor* Owner = GetOwner();
	if (!AbilitySystem || !Owner)
	{
		return;
	}

	for (FGameplayAbilitySpecHandle& Handle : SlotHandles)
	{
		if (Handle.IsValid())
		{
			AbilitySystem->ClearAbility(Handle);
		}
	}
	SlotAbilities.Init(nullptr, 4);
	SlotHandles.Init(FGameplayAbilitySpecHandle(), 4);

	bool bAnyRestored = false;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (Abilities.IsValidIndex(Index) && Abilities[Index])
		{
			AssignAbility(Index, Abilities[Index]);
			bAnyRestored = true;
		}
	}

	if (!bAnyRestored)
	{
		FGameplayEventData Payload;
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Owner,
			FGameplayTag::RequestGameplayTag(TEXT("Event.Abilities.Changed"), false), Payload);
	}
}

void UAbilitySlotsComponent::RemoveFromPool(TSubclassOf<UGameplayAbility> AbilityClass)
{
	AActor* Owner = GetOwner();
	if (!Owner || !AbilityClass)
	{
		return;
	}

	FArrayProperty* ArrayProperty = FindFProperty<FArrayProperty>(Owner->GetClass(), TEXT("Ability Class"));
	if (!ArrayProperty)
	{
		return;
	}

	FObjectPropertyBase* Inner = CastField<FObjectPropertyBase>(ArrayProperty->Inner);
	if (!Inner)
	{
		return;
	}

	FScriptArrayHelper Helper(ArrayProperty, ArrayProperty->ContainerPtrToValuePtr<void>(Owner));
	for (int32 Index = Helper.Num() - 1; Index >= 0; --Index)
	{
		UObject* Entry = Inner->GetObjectPropertyValue(Helper.GetRawPtr(Index));
		if (Entry == AbilityClass.Get())
		{
			Helper.RemoveValues(Index, 1);
		}
	}
}

void UAbilitySlotsComponent::AssignAbility(int32 SlotIndex, TSubclassOf<UGameplayAbility> AbilityClass)
{
	UAbilitySystemComponent* AbilitySystem = GetAbilitySystem();
	AActor* Owner = GetOwner();
	if (!AbilitySystem || !Owner || !AbilityClass || SlotIndex < 0 || SlotIndex >= 4)
	{
		return;
	}

	// Clear the ability currently in this slot.
	if (SlotHandles.IsValidIndex(SlotIndex) && SlotHandles[SlotIndex].IsValid())
	{
		AbilitySystem->ClearAbility(SlotHandles[SlotIndex]);
	}

	// The same ability in another slot is moved, not duplicated.
	for (int32 Index = 0; Index < SlotAbilities.Num(); ++Index)
	{
		if (Index != SlotIndex && SlotAbilities[Index] == AbilityClass)
		{
			if (SlotHandles.IsValidIndex(Index) && SlotHandles[Index].IsValid())
			{
				AbilitySystem->ClearAbility(SlotHandles[Index]);
			}
			SlotAbilities[Index] = nullptr;
			SlotHandles[Index] = FGameplayAbilitySpecHandle();
		}
	}

	FGameplayAbilitySpec Spec(AbilityClass, 1, INDEX_NONE, Owner);
	const FGameplayAbilitySpecHandle Handle = AbilitySystem->GiveAbility(Spec);

	SlotAbilities.SetNum(4);
	SlotHandles.SetNum(4);
	SlotAbilities[SlotIndex] = AbilityClass;
	SlotHandles[SlotIndex] = Handle;

	FGameplayEventData Payload;
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(Owner, FGameplayTag::RequestGameplayTag(TEXT("Event.Abilities.Changed"), false), Payload);
}
