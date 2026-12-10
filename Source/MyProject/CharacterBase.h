// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "Containers/StaticArray.h"
#include "CharacterBase.generated.h"

UENUM(BlueprintType)
enum class EStandUpgrade : uint8
{
	PrimaryDamage,
	MaxHealth,
	MoveSpeed,
	CooldownReduction,
	DamageReduction,
	Count UMETA(Hidden)
};

DECLARE_MULTICAST_DELEGATE(FStandUpgradesChanged);

UCLASS()
class MYPROJECT_API ACharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ACharacterBase();

	// Ability System Component
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AbilitySystem")
	UAbilitySystemComponent* AbilitySystemComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AbilitySystem")
	class UBasicAttributeSet* BasicAttributeSet;


protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AbilitySystem")
	EGameplayEffectReplicationMode ASCReplicationMode = EGameplayEffectReplicationMode::Minimal;


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void PossessedBy(AController* NewController) override;

	virtual void OnRep_PlayerState() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;


	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintCallable, Category = "Minibot")
	void BeginMinibotInteraction(USceneComponent* StandingPoint);

	UFUNCTION(BlueprintCallable, Category = "Minibot")
	void EndMinibotInteraction();

	/** Zero inherits the speed configured on Character Movement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float BaseMoveSpeed = 0.0f;

	UFUNCTION(BlueprintCallable, Category = "Stand Upgrades")
	void GrantRandomStandUpgrade();

	UFUNCTION(BlueprintPure, Category = "Stand Upgrades")
	int32 GetStandUpgradePercent(EStandUpgrade Upgrade) const;

	void GetStandUpgradePercents(TArray<int32>& OutPercents) const;
	void RestoreStandUpgrades(const TArray<int32>& Percents);

	UFUNCTION(BlueprintPure, Category = "Stand Upgrades")
	float ScalePrimaryShotDamage(float BaseDamage) const;

	UFUNCTION(BlueprintPure, Category = "Stand Upgrades")
	float ScaleAbilityCooldown(float BaseCooldown) const;

	float GetIncomingDamageMultiplier() const;
	EStandUpgrade GetLastStandUpgrade() const { return LastStandUpgrade; }
	FStandUpgradesChanged OnStandUpgradesChanged;

private:
	void RestorePersistentProgress();

	struct FMinibotReturnPose
	{
		FTransform ActorTransform;
		FRotator ControlRotation;
	};

	TOptional<FMinibotReturnPose> MinibotReturnPose;
	TStaticArray<int32, static_cast<int32>(EStandUpgrade::Count)> StandUpgradePercents{InPlace, 0};
	EStandUpgrade LastStandUpgrade = EStandUpgrade::Count;
};
