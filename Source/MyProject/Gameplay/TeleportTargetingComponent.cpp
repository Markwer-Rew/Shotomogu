#include "Gameplay/TeleportTargetingComponent.h"

#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Effects/TeleportArrowActor.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

UTeleportTargetingComponent::UTeleportTargetingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
}

bool UTeleportTargetingComponent::UpdateAimPoint(FVector& OutPoint) const
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return false;
	}

	FVector ViewLocation = Owner->GetActorLocation();
	FRotator ViewRotation = Owner->GetActorRotation();
	if (const APlayerController* PC = PlayerController.Get())
	{
		PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}

	const FVector Forward = ViewRotation.Vector();
	const FVector TraceEnd = ViewLocation + Forward * 1800.0f;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TeleportAim), false, Owner);
	FHitResult Hit;
	FVector Candidate = TraceEnd;
	bool bFound = false;

	if (World->LineTraceSingleByChannel(Hit, ViewLocation, TraceEnd, ECC_Visibility, QueryParams) && Hit.bBlockingHit)
	{
		Candidate = Hit.ImpactPoint;
		bFound = true;
	}
	else
	{
		// Aiming at the sky - drop the aim point onto the floor below.
		const FVector DownStart = TraceEnd + FVector(0.0f, 0.0f, 300.0f);
		const FVector DownEnd = TraceEnd - FVector(0.0f, 0.0f, 1500.0f);
		FHitResult FloorHit;
		if (World->LineTraceSingleByChannel(FloorHit, DownStart, DownEnd, ECC_Visibility, QueryParams) && FloorHit.bBlockingHit)
		{
			Candidate = FloorHit.ImpactPoint;
			bFound = true;
		}
	}

	if (!bFound)
	{
		return false;
	}

	// Keep the destination on walkable ground.
	FVector FloorStart = Candidate + FVector(0.0f, 0.0f, 300.0f);
	FVector FloorEnd = Candidate - FVector(0.0f, 0.0f, 1200.0f);
	FHitResult FloorHit;
	if (World->LineTraceSingleByChannel(FloorHit, FloorStart, FloorEnd, ECC_Visibility, QueryParams) && FloorHit.bBlockingHit)
	{
		Candidate = FloorHit.ImpactPoint;
	}

	// Do not teleport further than the max range.
	const FVector FromOwner = Candidate - Owner->GetActorLocation();
	if (FromOwner.Size() > 1800.0f)
	{
		Candidate = Owner->GetActorLocation() + FromOwner.GetSafeNormal() * 1800.0f;
	}

	OutPoint = Candidate;
	return true;
}

void UTeleportTargetingComponent::BeginTeleport(TSubclassOf<UGameplayAbility> InAbilityClass)
{
	AbilityClass = InAbilityClass;
	bAiming = false;
	bHasAim = false;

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

	if (!UpdateAimPoint(AimPoint))
	{
		CancelTeleport();
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Owner;
	if (ATeleportArrowActor* NewMarker = World->SpawnActor<ATeleportArrowActor>(ATeleportArrowActor::StaticClass(), AimPoint, FRotator::ZeroRotator, SpawnParams))
	{
		NewMarker->Init();
		Marker = NewMarker;
	}

	bAiming = true;
	if (IAbilitySystemInterface* AbilityInterface = Cast<IAbilitySystemInterface>(Owner))
	{
		if (UAbilitySystemComponent* ASC = AbilityInterface->GetAbilitySystemComponent())
		{
			ASC->AddLooseGameplayTag(FGameplayTag::RequestGameplayTag(TEXT("State.AbilityTargeting"), false));
		}
	}

}

void UTeleportTargetingComponent::ApplyCooldown()
{
	AActor* Owner = GetOwner();
	if (!Owner || !AbilityClass)
	{
		return;
	}

	UGameplayAbility* AbilityCDO = AbilityClass->GetDefaultObject<UGameplayAbility>();
	if (!AbilityCDO)
	{
		return;
	}

	TSubclassOf<UGameplayEffect> CooldownClass;
	if (FClassProperty* CooldownProperty = FindFProperty<FClassProperty>(UGameplayAbility::StaticClass(), TEXT("CooldownGameplayEffectClass")))
	{
		CooldownClass = Cast<UClass>(CooldownProperty->GetObjectPropertyValue_InContainer(AbilityCDO));
	}
	if (!CooldownClass)
	{
		return;
	}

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

void UTeleportTargetingComponent::ConfirmTeleport()
{
	if (!bAiming || !bHasAim)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		CancelTeleport();
		return;
	}

	bAiming = false;

	if (ATeleportArrowActor* ExistingMarker = Marker.Get())
	{
		ExistingMarker->Destroy();
	}
	Marker = nullptr;

	ApplyCooldown();

	if (ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
			Movement->SetMovementMode(MOVE_Walking);
		}
	}

	float HalfHeight = 90.0f;
	if (const ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (const UCapsuleComponent* Capsule = Character->GetCapsuleComponent())
		{
			HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
		}
	}

	// AimPoint is on the floor, so lift the capsule centre above it.
	Owner->SetActorLocation(AimPoint + FVector(0.0f, 0.0f, HalfHeight + 5.0f), true, nullptr, ETeleportType::TeleportPhysics);

	if (ACharacter* Character = Cast<ACharacter>(Owner))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->SetMovementMode(MOVE_Falling);
		}
	}

	DestroyComponent();
}

void UTeleportTargetingComponent::CancelTeleport()
{
	bAiming = false;
	if (ATeleportArrowActor* ExistingMarker = Marker.Get())
	{
		ExistingMarker->Destroy();
	}
	Marker = nullptr;
	DestroyComponent();
}

void UTeleportTargetingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bAiming)
	{
		return;
	}

	FVector NewPoint;
	bHasAim = UpdateAimPoint(NewPoint);
	if (bHasAim)
	{
		AimPoint = NewPoint;
		if (ATeleportArrowActor* ExistingMarker = Marker.Get())
		{
			ExistingMarker->SetActorLocation(AimPoint);
		}
	}

	if (APlayerController* PC = PlayerController.Get())
	{
		const bool bMouseDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
		if (bMouseDown && !bWasMouseDown && bHasAim)
		{
			ConfirmTeleport();
			return;
		}
		bWasMouseDown = bMouseDown;
	}
}

void UTeleportTargetingComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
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

	if (ATeleportArrowActor* ExistingMarker = Marker.Get())
	{
		ExistingMarker->Destroy();
	}
	Marker = nullptr;
	Super::EndPlay(EndPlayReason);
}
