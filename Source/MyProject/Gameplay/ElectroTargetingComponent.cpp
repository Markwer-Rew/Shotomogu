#include "Gameplay/ElectroTargetingComponent.h"

#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffect.h"
#include "AbilitySystemInterface.h"
#include "Components/CapsuleComponent.h"
#include "Effects/ElectroRingActor.h"
#include "Effects/LightningBeamActor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* TargetingTagName = TEXT("State.ElectroTargeting");
}

UElectroTargetingComponent::UElectroTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

void UElectroTargetingComponent::BeginTargeting(float InRadius, float InDamage, TSubclassOf<UGameplayAbility> InAbilityClass)
{
	AActor* Caster = GetOwner();
	UWorld* World = GetWorld();
	if (!Caster || !World)
	{
		return;
	}

	Cleanup();

	Radius = FMath::Max(50.0f, InRadius);
	Damage = FMath::Max(1.0f, InDamage);
	AbilityClass = InAbilityClass;
	bTargeting = true;

	FVector Origin = Caster->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(Caster))
	{
		if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			Origin.Z -= Capsule->GetScaledCapsuleHalfHeight() - 5.0f;
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Caster;
	if (AElectroRingActor* Ring = World->SpawnActor<AElectroRingActor>(AElectroRingActor::StaticClass(), Origin, FRotator::ZeroRotator, SpawnParams))
	{
		Ring->Init(Radius, 9999.0f, false, FLinearColor(0.05f, 0.5f, 3.0f, 0.75f));
		Indicator = Ring;
	}

	if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Caster))
	{
		if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
		{
			ASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TargetingTagName, false));
			ASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.AbilityTargeting"), false));
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(Caster->GetInstigatorController()))
	{
		PlayerController = PC;
		bWasMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	}
	else if (const APawn* Pawn = Cast<APawn>(Caster))
	{
		PlayerController = Cast<APlayerController>(Pawn->GetController());
		bWasMouseDown = PlayerController.IsValid() ? PlayerController->IsInputKeyDown(EKeys::LeftMouseButton) : false;
	}
}

void UElectroTargetingComponent::ConfirmTargeting()
{
	if (bTargeting)
	{
		ExecuteBurst();
	}
}

void UElectroTargetingComponent::CancelTargeting()
{
	Cleanup();
	DestroyComponent();
}

void UElectroTargetingComponent::Cleanup()
{
	bTargeting = false;

	if (AElectroRingActor* Ring = Indicator.Get())
	{
		Ring->Destroy();
	}
	Indicator = nullptr;

	if (AActor* Caster = GetOwner())
	{
		if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Caster))
		{
			if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
			{
				ASC->RemoveLooseGameplayTag(FGameplayTag::RequestGameplayTag(TargetingTagName, false));
				ASC->RemoveLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.AbilityTargeting"), false));
			}
		}
	}
}

void UElectroTargetingComponent::ExecuteBurst()
{
	AActor* Caster = GetOwner();
	UWorld* World = GetWorld();
	if (!Caster || !World)
	{
		Cleanup();
		DestroyComponent();
		return;
	}

	const FVector Origin = Caster->GetActorLocation();
	const FVector Ground = Origin - FVector(0.0f, 0.0f, Cast<ACharacter>(Caster) && Cast<ACharacter>(Caster)->GetCapsuleComponent()
		? Cast<ACharacter>(Caster)->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 5.0f
		: 0.0f);

	Cleanup();

	// Damage.
	TArray<AActor*> IgnoreActors;
	IgnoreActors.Add(Caster);
	UGameplayStatics::ApplyRadialDamage(World, Damage, Origin, Radius, nullptr, IgnoreActors, Caster,
		Caster->GetInstigatorController(), true, ECC_Visibility);

	// Cooldown starts only after the player confirms the ability.
	if (AbilityClass)
	{
		if (UGameplayAbility* AbilityCDO = AbilityClass->GetDefaultObject<UGameplayAbility>())
		{
			TSubclassOf<UGameplayEffect> CooldownClass;
			if (FClassProperty* CooldownProperty = FindFProperty<FClassProperty>(UGameplayAbility::StaticClass(), TEXT("CooldownGameplayEffectClass")))
			{
				CooldownClass = Cast<UClass>(CooldownProperty->GetObjectPropertyValue_InContainer(AbilityCDO));
			}
			if (CooldownClass)
			{
				if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Caster))
				{
					if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
					{
						FGameplayEffectContextHandle Context = ASC->MakeEffectContext();
						FGameplayEffectSpecHandle Spec = ASC->MakeOutgoingSpec(CooldownClass, 1.0f, Context);
						if (Spec.IsValid())
						{
							ASC->ApplyGameplayEffectSpecToSelf(*Spec.Data);
						}
					}
				}
			}
		}
	}

	// Shockwave ring.
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Caster;
	if (AElectroRingActor* Ring = World->SpawnActor<AElectroRingActor>(AElectroRingActor::StaticClass(), Ground, FRotator::ZeroRotator, SpawnParams))
	{
		Ring->Init(Radius, 0.45f, true, FLinearColor(0.15f, 0.8f, 5.0f, 1.0f));
	}

	// Electric arcs around the burst.
	const FVector ArcCenter = Origin + FVector(0.0f, 0.0f, 40.0f);
	for (int32 Index = 0; Index < 10; ++Index)
	{
		const float Angle = 2.0f * PI * Index / 10.0f + FMath::FRandRange(-0.15f, 0.15f);
		const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), FMath::FRandRange(-0.1f, 0.25f));
		const FVector End = ArcCenter + Direction * Radius * FMath::FRandRange(0.75f, 1.0f);
		if (ALightningBeamActor* Beam = World->SpawnActor<ALightningBeamActor>(ALightningBeamActor::StaticClass(), ArcCenter, FRotator::ZeroRotator, SpawnParams))
		{
			Beam->Init(ArcCenter, End, ArcCenter + FVector(0.0f, 0.0f, 150.0f));
		}
	}

	DestroyComponent();
}

void UElectroTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bTargeting)
	{
		return;
	}

	AActor* Caster = GetOwner();
	if (!Caster)
	{
		CancelTargeting();
		return;
	}

	if (AElectroRingActor* Ring = Indicator.Get())
	{
		FVector Origin = Caster->GetActorLocation();
		if (const ACharacter* Character = Cast<ACharacter>(Caster))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				Origin.Z -= Capsule->GetScaledCapsuleHalfHeight() - 5.0f;
			}
		}
		Ring->SetActorLocation(Origin);
	}

	if (APlayerController* PC = PlayerController.Get())
	{
		const bool bMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
		if (bMouseDown && !bWasMouseDown)
		{
			ExecuteBurst();
			return;
		}
		bWasMouseDown = bMouseDown;
	}
}

void UElectroTargetingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Cleanup();
	Super::EndPlay(EndPlayReason);
}
