#include "Gameplay/PlayerProgressSubsystem.h"

#include "Abilities/GameplayAbility.h"
#include "Blueprint/UserWidget.h"
#include "CharacterBase.h"
#include "Components/ActorComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Gameplay/AbilitySlotsComponent.h"
#include "UObject/UnrealType.h"

namespace
{
	UActorComponent* FindWallet(AActor* Player)
	{
		if (!Player)
		{
			return nullptr;
		}
		for (UActorComponent* Component : Player->GetComponents())
		{
			if (Component && Component->GetClass()->GetName() == TEXT("BC_Coin_and_Soul_C"))
			{
				return Component;
			}
		}
		return nullptr;
	}

	int32 ReadIntProperty(UActorComponent* Wallet, const TCHAR* PropertyName)
	{
		if (const FIntProperty* Property = FindFProperty<FIntProperty>(Wallet->GetClass(), PropertyName))
		{
			return Property->GetPropertyValue_InContainer(Wallet);
		}
		return 0;
	}

	void WriteIntProperty(UActorComponent* Wallet, const TCHAR* PropertyName, int32 Value)
	{
		if (FIntProperty* Property = FindFProperty<FIntProperty>(Wallet->GetClass(), PropertyName))
		{
			Property->SetPropertyValue_InContainer(Wallet, Value);
		}
	}

	UUserWidget* FindChildWidget(UObject* Owner, const TCHAR* PropertyName)
	{
		if (!Owner)
		{
			return nullptr;
		}
		const FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Owner->GetClass(), PropertyName);
		return Property ? Cast<UUserWidget>(Property->GetObjectPropertyValue_InContainer(Owner)) : nullptr;
	}

	/** The input nodes activate by class from the range widget's Keyboard_1..4 variables. */
	void RestoreAbilityKeyBindings(AActor* Player, const TArray<TSubclassOf<UGameplayAbility>>& Abilities)
	{
		UUserWidget* MainWidget = FindChildWidget(Player, TEXT("MainWidget"));
		UUserWidget* RangeWidget = FindChildWidget(MainWidget, TEXT("WBP_RangeAbilities"));
		if (!RangeWidget)
		{
			return;
		}

		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FName PropertyName(*FString::Printf(TEXT("Keyboard_%d"), Index + 1));
			if (FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(RangeWidget->GetClass(), PropertyName))
			{
				UClass* AbilityClass = Abilities.IsValidIndex(Index) ? Abilities[Index].Get() : nullptr;
				Property->SetObjectPropertyValue_InContainer(RangeWidget, AbilityClass);
			}
		}
	}
}

UPlayerProgressSubsystem* UPlayerProgressSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPlayerProgressSubsystem>() : nullptr;
}

void UPlayerProgressSubsystem::ResetRunProgress(const UObject* WorldContextObject)
{
	if (UPlayerProgressSubsystem* Progress = Get(WorldContextObject))
	{
		// The outgoing pawn calls CaptureFromPlayer during travel; don't recreate this run's snapshot.
		Progress->DiscardedWorld = WorldContextObject->GetWorld();
		Progress->bHasSavedProgress = false;
		Progress->Coins = 0;
		Progress->StandPrice = 0;
		Progress->SlotAbilities.Reset();
		Progress->StandPercents.Reset();
	}
}

void UPlayerProgressSubsystem::CaptureFromPlayer(ACharacterBase* Player)
{
	if (!Player || Player->GetWorld() == DiscardedWorld.Get())
	{
		return;
	}

	if (UActorComponent* Wallet = FindWallet(Player))
	{
		Coins = ReadIntProperty(Wallet, TEXT("Coin"));
		StandPrice = ReadIntProperty(Wallet, TEXT("Stand"));
	}

	if (const UAbilitySlotsComponent* Slots = Player->FindComponentByClass<UAbilitySlotsComponent>())
	{
		SlotAbilities = Slots->GetSlotAbilities();
	}

	Player->GetStandUpgradePercents(StandPercents);
	bHasSavedProgress = true;
}

void UPlayerProgressSubsystem::ApplyToPlayer(ACharacterBase* Player)
{
	if (!Player || !bHasSavedProgress)
	{
		return;
	}

	if (UActorComponent* Wallet = FindWallet(Player))
	{
		WriteIntProperty(Wallet, TEXT("Coin"), Coins);
		WriteIntProperty(Wallet, TEXT("Stand"), StandPrice);
	}

	UAbilitySlotsComponent* Slots = Player->FindComponentByClass<UAbilitySlotsComponent>();
	if (!Slots)
	{
		Slots = NewObject<UAbilitySlotsComponent>(Player);
		Slots->RegisterComponent();
	}
	Slots->RestoreSlots(SlotAbilities);
	RestoreAbilityKeyBindings(Player, SlotAbilities);

	Player->RestoreStandUpgrades(StandPercents);
}
