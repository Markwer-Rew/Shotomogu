#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GameplayAbilitySpec.h"
#include "AbilityUILibrary.generated.h"

class UImage;

/** Helpers for ability icons in UI. */
UCLASS()
class MYPROJECT_API UAbilityUILibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Sets the icon texture from the ability class defaults (Image property). */
	UFUNCTION(BlueprintCallable, Category = "UI")
	static void SetAbilityIcon(UImage* IconImage, UClass* AbilityClass);

	/** Quiet version of GetGameplayAbilityFromSpecHandle (no error spam for empty slots). */
	UFUNCTION(BlueprintPure, Category = "UI")
	static class UGameplayAbility* GetAbilityFromSpec(class UAbilitySystemComponent* AbilitySystem, FGameplayAbilitySpecHandle Handle);

	/** Grants an ability into one of the four slots (replaces the old one). */
	UFUNCTION(BlueprintCallable, Category = "UI")
	static void AssignAbilityToSlot(AActor* Character, int32 SlotIndex, UClass* AbilityClass);

	/** Specs of the four slots (invalid handles for empty slots). */
	UFUNCTION(BlueprintCallable, Category = "UI")
	static TArray<FGameplayAbilitySpecHandle> GetSlotAbilityHandles(class UAbilitySystemComponent* AbilitySystem);

	/** 1-4 for the slot that owns this spec, 0 when not found. */
	UFUNCTION(BlueprintPure, Category = "UI")
	static int32 GetSlotNumberForSpec(class UAbilitySystemComponent* AbilitySystem, FGameplayAbilitySpecHandle Handle);

	/** 1-4 based on the widget position inside its parent panel. */
	UFUNCTION(BlueprintPure, Category = "UI")
	static int32 GetSlotNumberFromWidget(class UUserWidget* Widget);

	/** Writes the slot number into the card "Name" label (1-4). */
	UFUNCTION(BlueprintCallable, Category = "UI")
	static void UpdateSlotBadge(class UUserWidget* Widget);
};
