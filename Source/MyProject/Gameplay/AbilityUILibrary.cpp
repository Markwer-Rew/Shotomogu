#include "Gameplay/AbilityUILibrary.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/PanelSlot.h"
#include "Components/PanelWidget.h"
#include "Gameplay/AbilitySlotsComponent.h"
#include "Engine/Texture2D.h"

void UAbilityUILibrary::SetAbilityIcon(UImage* IconImage, UClass* AbilityClass)
{
	if (!IconImage)
	{
		return;
	}

	UTexture2D* IconTexture = nullptr;
	if (AbilityClass)
	{
		if (const UGameplayAbility* AbilityCDO = Cast<UGameplayAbility>(AbilityClass->GetDefaultObject()))
		{
			if (FSoftObjectProperty* SoftImageProperty = FindFProperty<FSoftObjectProperty>(AbilityCDO->GetClass(), TEXT("Image")))
			{
				IconTexture = Cast<UTexture2D>(SoftImageProperty->GetPropertyValue_InContainer(AbilityCDO).LoadSynchronous());
			}
			else if (FObjectPropertyBase* ImageProperty = FindFProperty<FObjectPropertyBase>(AbilityCDO->GetClass(), TEXT("Image")))
			{
				IconTexture = Cast<UTexture2D>(ImageProperty->GetObjectPropertyValue_InContainer(AbilityCDO));
			}
		}
	}

	if (IconTexture)
	{
		IconImage->SetBrushFromTexture(IconTexture, false);
		IconImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	else
	{
		IconImage->SetVisibility(ESlateVisibility::Collapsed);
	}
}

UGameplayAbility* UAbilityUILibrary::GetAbilityFromSpec(UAbilitySystemComponent* AbilitySystem, FGameplayAbilitySpecHandle Handle)
{
	if (!AbilitySystem || !Handle.IsValid())
	{
		return nullptr;
	}

	if (FGameplayAbilitySpec* Spec = AbilitySystem->FindAbilitySpecFromHandle(Handle))
	{
		if (UGameplayAbility* Instance = Spec->GetPrimaryInstance())
		{
			return Instance;
		}
		return Spec->Ability;
	}

	return nullptr;
}
void UAbilityUILibrary::AssignAbilityToSlot(AActor* Character, int32 SlotIndex, UClass* AbilityClass)
{
	if (!Character || !AbilityClass)
	{
		return;
	}

	UAbilitySlotsComponent* Slots = Character->FindComponentByClass<UAbilitySlotsComponent>();
	if (!Slots)
	{
		Slots = NewObject<UAbilitySlotsComponent>(Character);
		Slots->RegisterComponent();
	}

	Slots->AssignAbility(SlotIndex, AbilityClass);
}

TArray<FGameplayAbilitySpecHandle> UAbilityUILibrary::GetSlotAbilityHandles(UAbilitySystemComponent* AbilitySystem)
{
	TArray<FGameplayAbilitySpecHandle> Handles;
	Handles.SetNum(4);

	if (!AbilitySystem)
	{
		return Handles;
	}

	AActor* Owner = AbilitySystem->GetOwner();
	if (!Owner)
	{
		return Handles;
	}

	UAbilitySlotsComponent* Slots = Owner->FindComponentByClass<UAbilitySlotsComponent>();
	if (!Slots)
	{
		Slots = NewObject<UAbilitySlotsComponent>(Owner);
		Slots->RegisterComponent();
	}

	return Slots->GetSlotHandles();
}
int32 UAbilityUILibrary::GetSlotNumberForSpec(UAbilitySystemComponent* AbilitySystem, FGameplayAbilitySpecHandle Handle)
{
	if (!AbilitySystem || !Handle.IsValid())
	{
		return 0;
	}

	AActor* Owner = AbilitySystem->GetOwner();
	if (!Owner)
	{
		return 0;
	}

	UAbilitySlotsComponent* Slots = Owner->FindComponentByClass<UAbilitySlotsComponent>();
	if (!Slots)
	{
		return 0;
	}

	const TArray<FGameplayAbilitySpecHandle> Handles = Slots->GetSlotHandles();
	for (int32 Index = 0; Index < Handles.Num(); ++Index)
	{
		if (Handles[Index] == Handle)
		{
			return Index + 1;
		}
	}
	return 0;
}
int32 UAbilityUILibrary::GetSlotNumberFromWidget(UUserWidget* Widget)
{
	if (!Widget || !Widget->Slot)
	{
		return 0;
	}

	UPanelWidget* Parent = Widget->Slot->Parent;
	if (!Parent)
	{
		return 0;
	}

	return Parent->GetChildIndex(Widget) + 1;
}
void UAbilityUILibrary::UpdateSlotBadge(UUserWidget* Widget)
{
	if (!Widget)
	{
		return;
	}

	const int32 SlotNumber = GetSlotNumberFromWidget(Widget);
	if (UTextBlock* Label = Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("Name"))))
	{
		Label->SetText(FText::AsNumber(SlotNumber));
		Label->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}