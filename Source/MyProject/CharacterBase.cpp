// Fill out your copyright notice in the Description page of Project Settings.


#include "CharacterBase.h"

#include "AtributeSets/BasicAttributeSet.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Gameplay/CharacterAbilitySystemComponent.h"
#include "Gameplay/PlayerProgressSubsystem.h"
#include "TimerManager.h"

namespace
{
	constexpr int32 MinStandUpgradePercent = 5;
	constexpr int32 MaxStandUpgradePercent = 15;
	constexpr int32 MaxReductionPercent = 95;

	int32 RollStandUpgradePercent()
	{
		constexpr int32 OutcomeCount = MaxStandUpgradePercent - MinStandUpgradePercent + 1;
		// Lower percentages get progressively more tickets: 5 has 11, and 15 has 1.
		int32 Ticket = FMath::RandHelper(OutcomeCount * (OutcomeCount + 1) / 2);
		for (int32 Percent = MinStandUpgradePercent; Percent < MaxStandUpgradePercent; ++Percent)
		{
			const int32 Weight = MaxStandUpgradePercent - Percent + 1;
			if (Ticket < Weight)
			{
				return Percent;
			}
			Ticket -= Weight;
		}
		return MaxStandUpgradePercent;
	}
}

// Sets default values
ACharacterBase::ACharacterBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Add the ability system component
	AbilitySystemComponent = CreateDefaultSubobject<UCharacterAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(ASCReplicationMode);
	
	// Add basic attribute set
	BasicAttributeSet = CreateDefaultSubobject<UBasicAttributeSet>(TEXT("BasicAttributeSet"));
}

// Called when the game starts or when spawned
void ACharacterBase::BeginPlay()
{
	Super::BeginPlay();

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (BaseMoveSpeed <= 0.0f)
	{
		BaseMoveSpeed = Movement->MaxWalkSpeed;
	}
	Movement->MaxWalkSpeed = BaseMoveSpeed;

	if (UPlayerProgressSubsystem* Progress = UPlayerProgressSubsystem::Get(this))
	{
		if (Progress->HasSavedProgress())
		{
			GetWorldTimerManager().SetTimerForNextTick(this, &ACharacterBase::RestorePersistentProgress);
		}
	}
}

void ACharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// OpenLevel destroys the pawn before the level itself ends, so save on any teardown.
	if (UPlayerProgressSubsystem* Progress = UPlayerProgressSubsystem::Get(this))
	{
		Progress->CaptureFromPlayer(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ACharacterBase::RestorePersistentProgress()
{
	if (UPlayerProgressSubsystem* Progress = UPlayerProgressSubsystem::Get(this))
	{
		Progress->ApplyToPlayer(this);
	}
}

// Called every frame
void ACharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ACharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void ACharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this,this);
	}
}

void ACharacterBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this,this);
	}
}

UAbilitySystemComponent* ACharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACharacterBase::BeginMinibotInteraction(USceneComponent* StandingPoint)
{
	ConsumeMovementInputVector();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->StopMovementImmediately();

	const AActor* Bot = StandingPoint ? StandingPoint->GetOwner() : nullptr;
	AController* PlayerController = GetController();
	if (!Bot || !PlayerController || MinibotReturnPose.IsSet())
	{
		return;
	}

	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Feet = StandingPoint->GetComponentLocation();
	const FVector SearchHeight(0.0, 0.0, HalfHeight);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(MinibotStandingFloor), false, this);
	Query.AddIgnoredActor(Bot);

	FHitResult Floor;
	if (!GetWorld()->LineTraceSingleByProfile(Floor, Feet + SearchHeight, Feet - SearchHeight, Capsule->GetCollisionProfileName(), Query)
		|| !Movement->IsWalkable(Floor))
	{
		return;
	}

	const FVector StandingLocation = Floor.ImpactPoint + FVector(0.0, 0.0, HalfHeight + UCharacterMovementComponent::MIN_FLOOR_DIST);
	const FVector ToBot = Bot->GetActorLocation() - StandingLocation;
	const FRotator Facing(0.0, ToBot.Rotation().Yaw, 0.0);
	const FMinibotReturnPose ReturnPose{GetActorTransform(), PlayerController->GetControlRotation()};
	if (TeleportTo(StandingLocation, Facing))
	{
		MinibotReturnPose = ReturnPose;
		FRotator ControlRotation = ReturnPose.ControlRotation;
		ControlRotation.Yaw = Facing.Yaw;
		PlayerController->SetControlRotation(ControlRotation);
	}
}

void ACharacterBase::EndMinibotInteraction()
{
	if (!MinibotReturnPose.IsSet())
	{
		return;
	}

	const FMinibotReturnPose ReturnPose = MinibotReturnPose.GetValue();
	MinibotReturnPose.Reset();
	// If the old spot has become blocked, keep the current safe position.
	TeleportTo(ReturnPose.ActorTransform.GetLocation(), ReturnPose.ActorTransform.Rotator());
	if (AController* PlayerController = GetController())
	{
		PlayerController->SetControlRotation(ReturnPose.ControlRotation);
	}
}

void ACharacterBase::GrantRandomStandUpgrade()
{
	const int32 Percent = RollStandUpgradePercent();
	TArray<EStandUpgrade, TInlineAllocator<static_cast<int32>(EStandUpgrade::Count)>> EligibleUpgrades;
	for (int32 Index = 0; Index < static_cast<int32>(EStandUpgrade::Count); ++Index)
	{
		const EStandUpgrade Upgrade = static_cast<EStandUpgrade>(Index);
		const bool bIsReduction = Upgrade == EStandUpgrade::CooldownReduction || Upgrade == EStandUpgrade::DamageReduction;
		if (!bIsReduction || StandUpgradePercents[Index] + Percent <= MaxReductionPercent)
		{
			EligibleUpgrades.Add(Upgrade);
		}
	}

	LastStandUpgrade = EligibleUpgrades[FMath::RandHelper(EligibleUpgrades.Num())];
	const int32 OldPercent = GetStandUpgradePercent(LastStandUpgrade);
	StandUpgradePercents[static_cast<int32>(LastStandUpgrade)] += Percent;
	const float UpgradeMultiplier = 1.0f + GetStandUpgradePercent(LastStandUpgrade) * 0.01f;

	if (LastStandUpgrade == EStandUpgrade::MaxHealth)
	{
		const FGameplayAttribute Attribute = UBasicAttributeSet::GetMaxHealthAttribute();
		const float BaseHealth = AbilitySystemComponent->GetNumericAttributeBase(Attribute);
		AbilitySystemComponent->SetNumericAttributeBase(Attribute, BaseHealth * UpgradeMultiplier / (1.0f + OldPercent * 0.01f));
	}
	else if (LastStandUpgrade == EStandUpgrade::MoveSpeed)
	{
		GetCharacterMovement()->MaxWalkSpeed = BaseMoveSpeed * UpgradeMultiplier;
	}

	OnStandUpgradesChanged.Broadcast();
}

int32 ACharacterBase::GetStandUpgradePercent(EStandUpgrade Upgrade) const
{
	const int32 Index = static_cast<int32>(Upgrade);
	return Index < static_cast<int32>(EStandUpgrade::Count) ? StandUpgradePercents[Index] : 0;
}

void ACharacterBase::GetStandUpgradePercents(TArray<int32>& OutPercents) const
{
	OutPercents.SetNum(static_cast<int32>(EStandUpgrade::Count));
	for (int32 Index = 0; Index < OutPercents.Num(); ++Index)
	{
		OutPercents[Index] = StandUpgradePercents[Index];
	}
}

void ACharacterBase::RestoreStandUpgrades(const TArray<int32>& Percents)
{
	for (int32 Index = 0; Index < static_cast<int32>(EStandUpgrade::Count); ++Index)
	{
		StandUpgradePercents[Index] = Percents.IsValidIndex(Index) ? FMath::Max(0, Percents[Index]) : 0;
	}
	LastStandUpgrade = EStandUpgrade::Count;

	if (AbilitySystemComponent)
	{
		const FGameplayAttribute MaxHealthAttribute = UBasicAttributeSet::GetMaxHealthAttribute();
		const float HealthMultiplier = 1.0f + GetStandUpgradePercent(EStandUpgrade::MaxHealth) * 0.01f;
		const float NewMaxHealth = AbilitySystemComponent->GetNumericAttributeBase(MaxHealthAttribute) * HealthMultiplier;
		AbilitySystemComponent->SetNumericAttributeBase(MaxHealthAttribute, NewMaxHealth);
		// New levels start at full health with the restored maximum.
		AbilitySystemComponent->SetNumericAttributeBase(UBasicAttributeSet::GetHealthAttribute(), NewMaxHealth);
	}

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = BaseMoveSpeed * (1.0f + GetStandUpgradePercent(EStandUpgrade::MoveSpeed) * 0.01f);
	}

	OnStandUpgradesChanged.Broadcast();
}

float ACharacterBase::ScalePrimaryShotDamage(float BaseDamage) const
{
	return BaseDamage * (1.0f + GetStandUpgradePercent(EStandUpgrade::PrimaryDamage) * 0.01f);
}

float ACharacterBase::ScaleAbilityCooldown(float BaseCooldown) const
{
	return BaseCooldown * (1.0f - GetStandUpgradePercent(EStandUpgrade::CooldownReduction) * 0.01f);
}

float ACharacterBase::GetIncomingDamageMultiplier() const
{
	return 1.0f - GetStandUpgradePercent(EStandUpgrade::DamageReduction) * 0.01f;
}
