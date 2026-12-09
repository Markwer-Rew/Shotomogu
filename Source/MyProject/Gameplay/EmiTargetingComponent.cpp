#include "Gameplay/EmiTargetingComponent.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Components/CapsuleComponent.h"
#include "Effects/EmiConeActor.h"
#include "Effects/EnergyBeamActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

UEmiTargetingComponent::UEmiTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

float UEmiTargetingComponent::GetAimYaw() const
{
	if (const APlayerController* PC = PlayerController.Get())
	{
		return PC->GetControlRotation().Yaw;
	}
	if (const AActor* Owner = GetOwner())
	{
		return Owner->GetActorRotation().Yaw;
	}
	return 0.0f;
}

void UEmiTargetingComponent::BeginEmi(TSubclassOf<UGameplayAbility> InAbilityClass)
{
	AbilityClass = InAbilityClass;
	bTargeting = false;

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(Owner->GetInstigatorController()))
	{
		PlayerController = PC;
	}
	else if (const APawn* Pawn = Cast<APawn>(Owner))
	{
		PlayerController = Cast<APlayerController>(Pawn->GetController());
	}
	if (APlayerController* PC = PlayerController.Get())
	{
		bWasMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	}
	if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Owner))
	{
		if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
		{
			ASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.AbilityTargeting"), false));
		}
	}


	FVector Origin = Owner->GetActorLocation();
	if (const ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			Origin.Z -= Capsule->GetScaledCapsuleHalfHeight();
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Owner;
	if (AEmiConeActor* NewCone = World->SpawnActor<AEmiConeActor>(AEmiConeActor::StaticClass(), Origin, FRotator(0.0f, GetAimYaw(), 0.0f), SpawnParams))
	{
		NewCone->Init(Radius, HalfAngle);
		Cone = NewCone;
	}

	bTargeting = true;
}

void UEmiTargetingComponent::ExecuteEmi()
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		CancelEmi();
		return;
	}

	bTargeting = false;

	if (AEmiConeActor* ExistingCone = Cone.Get())
	{
		ExistingCone->Destroy();
	}
	Cone = nullptr;

	// Cooldown after confirmation.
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
				if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Owner))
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

	const FVector Origin = Owner->GetActorLocation();
	const FVector Forward = FRotator(0.0f, GetAimYaw(), 0.0f).Vector();
	const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(HalfAngle));

	// Damage all pawns inside the cone.
	TArray<AActor*> Pawns;
	UGameplayStatics::GetAllActorsOfClass(World, APawn::StaticClass(), Pawns);
	for (AActor* Pawn : Pawns)
	{
		if (!Pawn || Pawn == Owner)
		{
			continue;
		}
		FVector ToTarget = Pawn->GetActorLocation() - Origin;
		ToTarget.Z = 0.0f;
		const float Distance = ToTarget.Size();
		if (Distance < 1.0f || Distance > Radius)
		{
			continue;
		}
		if (FVector::DotProduct(ToTarget / Distance, Forward) < CosHalfAngle)
		{
			continue;
		}
		UGameplayStatics::ApplyDamage(Pawn, Damage, Owner->GetInstigatorController(), Owner, nullptr);

		// Stun: put the enemy AI into its Frozen state.
		if (APawn* PawnActor = Cast<APawn>(Pawn))
		{
			if (AController* VictimController = PawnActor->GetController())
			{
				if (UFunction* FrozenFunction = VictimController->FindFunction(TEXT("SetStateAsFrozen")))
				{
					VictimController->ProcessEvent(FrozenFunction, nullptr);
				}
			}
		}
	}

	// Dragon Ball style energy ray along the cone.
	const FVector BeamStart = Origin + FVector(0.0f, 0.0f, 60.0f) + Forward * 70.0f;
	if (AEnergyBeamActor* Beam = World->SpawnActor<AEnergyBeamActor>(AEnergyBeamActor::StaticClass(), BeamStart, FRotator::ZeroRotator))
	{
		Beam->Init(BeamStart, Forward, Radius - 70.0f);
	}

	DestroyComponent();
}

void UEmiTargetingComponent::ConfirmEmi()
{
	if (bTargeting)
	{
		ExecuteEmi();
	}
}

void UEmiTargetingComponent::CancelEmi()
{
	bTargeting = false;
	if (AEmiConeActor* ExistingCone = Cone.Get())
	{
		ExistingCone->Destroy();
	}
	Cone = nullptr;
	DestroyComponent();
}

void UEmiTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bTargeting)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		CancelEmi();
		return;
	}

	if (AEmiConeActor* ExistingCone = Cone.Get())
	{
		FVector Origin = Owner->GetActorLocation();
		if (const ACharacter* Character = Cast<ACharacter>(Owner))
		{
			if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
			{
				Origin.Z -= Capsule->GetScaledCapsuleHalfHeight();
			}
		}
		ExistingCone->SetActorLocation(Origin);
		ExistingCone->SetActorRotation(FRotator(0.0f, GetAimYaw(), 0.0f));
	}

	if (APlayerController* PC = PlayerController.Get())
	{
		const bool bMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
		if (bMouseDown && !bWasMouseDown)
		{
			ExecuteEmi();
			return;
		}
		bWasMouseDown = bMouseDown;
	}
}

void UEmiTargetingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActor* Owner = GetOwner())
	{
		if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Owner))
		{
			if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
			{
				ASC->RemoveLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.AbilityTargeting"), false));
			}
		}
	}

	if (AEmiConeActor* ExistingCone = Cone.Get())
	{
		ExistingCone->Destroy();
	}
	Cone = nullptr;
	Super::EndPlay(EndPlayReason);
}
